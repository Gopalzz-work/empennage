/* The memory of buffers and images comes from a small number of large blocks. A heap divides each block. */

#include "gpu_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>

enum {
    BLOCKS_MAX = 32,
    BLOCK_SIZE = 64 * 1024 * 1024 /* bytes. A larger object gets its own block. */
};

/* A block contains only images or only buffers, because Vulkan needs a distance between the two kinds. */
typedef struct block {
    VkDeviceMemory memory; /* VK_NULL_HANDLE: this place is free. */
    emp_gpu_heap_t *heap;
    VkDeviceSize size;
    uint32_t type;
    emp_gpu_memory_kind_t kind;
    void *data;
} block_t;

static block_t blocks[BLOCKS_MAX];
static uint32_t allocation_count;

uint32_t emp_gpu_allocation_count(void)
{
    return allocation_count;
}

/* Finds the first memory type with the properties of this kind. Vulkan puts the faster types first. */
static bool find_type(uint32_t permitted_types, emp_gpu_memory_kind_t kind, uint32_t *type)
{
    const VkMemoryPropertyFlags needed =
        kind == EMP_GPU_MEMORY_IMAGE ? VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
                                     : VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    VkPhysicalDeviceMemoryProperties properties;
    emp_vk.GetPhysicalDeviceMemoryProperties(emp_gpu_device()->physical_device, &properties);
    for (uint32_t i = 0; i < properties.memoryTypeCount; i++) {
        if ((permitted_types & (1U << i)) != 0U && (properties.memoryTypes[i].propertyFlags & needed) == needed) {
            *type = i;
            return true;
        }
    }
    return false;
}

static void destroy_block(block_t *block)
{
    emp_gpu_heap_destroy(block->heap);
    if (block->memory != VK_NULL_HANDLE) {
        emp_vk.FreeMemory(emp_gpu_device()->device, block->memory, NULL); /* This also ends the mapping. */
    }
    *block = (block_t){0};
}

static emp_result_t fill_block(block_t *block)
{
    const VkDevice device = emp_gpu_device()->device;
    const VkMemoryAllocateInfo info = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = block->size,
        .memoryTypeIndex = block->type,
    };
    emp_result_t result =
        emp_gpu_check(emp_vk.AllocateMemory(device, &info, NULL, &block->memory), "vkAllocateMemory");
    if (result != EMP_OK) {
        return result;
    }
    allocation_count++;
    if (block->kind == EMP_GPU_MEMORY_BUFFER) {
        result = emp_gpu_check(emp_vk.MapMemory(device, block->memory, 0, VK_WHOLE_SIZE, 0, &block->data),
                               "vkMapMemory");
    }
    return result == EMP_OK ? emp_gpu_heap_create(block->size, 1, &block->heap) : result;
}

/* Makes a block for a minimum of size bytes and writes its index. */
static emp_result_t make_block(uint32_t type, emp_gpu_memory_kind_t kind, VkDeviceSize size, size_t *index)
{
    for (size_t i = 0; i < BLOCKS_MAX; i++) {
        if (blocks[i].memory == VK_NULL_HANDLE) {
            blocks[i] = (block_t){.type = type, .kind = kind, .size = size > BLOCK_SIZE ? size : BLOCK_SIZE};
            const emp_result_t result = fill_block(&blocks[i]);
            if (result != EMP_OK) {
                destroy_block(&blocks[i]);
                return result;
            }
            *index = i;
            return EMP_OK;
        }
    }
    emp_log(EMP_LOG_ERROR, "The GPU memory is full: all %d blocks are in use.", (int)BLOCKS_MAX);
    return EMP_ERROR_LIMIT_REACHED;
}

static emp_result_t take_from(size_t index, const VkMemoryRequirements *requirements, emp_gpu_memory_t *memory)
{
    const block_t *block = &blocks[index];
    emp_gpu_range_t range;
    const emp_result_t result = emp_gpu_heap_take(block->heap, requirements->size, requirements->alignment,
                                                  EMP_GPU_RANGE_BUFFER, &range);
    if (result == EMP_OK) {
        *memory = (emp_gpu_memory_t){
            .memory = block->memory,
            .offset = range.offset,
            .data = block->data != NULL ? (unsigned char *)block->data + range.offset : NULL,
            .block = index,
            .range = range,
        };
    }
    return result;
}

emp_result_t emp_gpu_memory_take(const VkMemoryRequirements *requirements, emp_gpu_memory_kind_t kind,
                                 emp_gpu_memory_t *memory)
{
    *memory = (emp_gpu_memory_t){0};
    uint32_t type = 0;
    if (!find_type(requirements->memoryTypeBits, kind, &type)) {
        emp_log(EMP_LOG_ERROR, "The GPU has no memory of the necessary type.");
        return EMP_ERROR_GPU;
    }
    for (size_t i = 0; i < BLOCKS_MAX; i++) {
        if (blocks[i].memory != VK_NULL_HANDLE && blocks[i].type == type && blocks[i].kind == kind &&
            take_from(i, requirements, memory) == EMP_OK) {
            return EMP_OK;
        }
    }
    size_t new_block = 0;
    const emp_result_t result = make_block(type, kind, requirements->size, &new_block);
    return result == EMP_OK ? take_from(new_block, requirements, memory) : result;
}

void emp_gpu_memory_release(emp_gpu_memory_t *memory)
{
    if (memory->memory != VK_NULL_HANDLE) {
        block_t *block = &blocks[memory->block];
        const emp_result_t result = emp_gpu_heap_release(block->heap, memory->range);
        emp_assert(result == EMP_OK, "The GPU memory is reserved until this call.");
        /* The next large object usually has a different size, for example the image of a window that changes its size. */
        if (block->size > BLOCK_SIZE && emp_gpu_heap_used(block->heap) == 0U) {
            destroy_block(block);
        }
    }
    *memory = (emp_gpu_memory_t){0};
}

void emp_gpu_memory_stop(void)
{
    for (size_t i = 0; i < BLOCKS_MAX; i++) {
        if (blocks[i].memory != VK_NULL_HANDLE) {
            emp_assert(emp_gpu_heap_used(blocks[i].heap) == 0U, "All GPU objects are destroyed before the stop.");
            destroy_block(&blocks[i]);
        }
    }
    allocation_count = 0;
}

/* --- Buffers --- */

emp_result_t emp_gpu_buffer_create(VkDeviceSize size, VkBufferUsageFlags usage, emp_gpu_buffer_t *buffer)
{
    const VkDevice device = emp_gpu_device()->device;
    const VkBufferCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = size,
        .usage = usage,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };
    emp_result_t result = emp_gpu_check(emp_vk.CreateBuffer(device, &info, NULL, &buffer->buffer), "vkCreateBuffer");
    if (result != EMP_OK) {
        return result;
    }
    VkMemoryRequirements requirements;
    emp_vk.GetBufferMemoryRequirements(device, buffer->buffer, &requirements);
    result = emp_gpu_memory_take(&requirements, EMP_GPU_MEMORY_BUFFER, &buffer->memory);
    if (result != EMP_OK) {
        return result;
    }
    return emp_gpu_check(
        emp_vk.BindBufferMemory(device, buffer->buffer, buffer->memory.memory, buffer->memory.offset),
        "vkBindBufferMemory");
}

void emp_gpu_buffer_destroy(emp_gpu_buffer_t *buffer)
{
    if (buffer->buffer != VK_NULL_HANDLE) {
        emp_vk.DestroyBuffer(emp_gpu_device()->device, buffer->buffer, NULL);
    }
    emp_gpu_memory_release(&buffer->memory);
    *buffer = (emp_gpu_buffer_t){0};
}
