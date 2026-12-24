/* The memory of buffers and images comes from a small number of large blocks. A heap divides each block. */

#include "gpu_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>

enum {
    BLOCKS_MAX = 32,
    /* bytes. The first block of a memory type. Each next one has twice the size. A slow GPU uses more upload buffers at the same
     * time, and a steady frame must find space for them. With 4 MB, a steady frame sometimes needed a new block. */
    BLOCK_SIZE_MIN = 16 * 1024 * 1024,
    BLOCK_SIZE_MAX = 64 * 1024 * 1024 /* bytes. A larger object gets its own block. */
};

/* Images and buffers share a block if they use the same memory type. The heap keeps the necessary distance. */
typedef struct block {
    VkDeviceMemory memory; /* VK_NULL_HANDLE: this place is free. */
    emp_gpu_heap_t *heap;
    VkDeviceSize size;
    uint32_t type;
    void *data; /* the address for the CPU, or NULL if the CPU cannot see this type */
} block_t;

static block_t blocks[BLOCKS_MAX];
static uint32_t allocation_count;

/* The values of the device that this file needs. emp_gpu_memory_start reads them. */
static VkPhysicalDeviceMemoryProperties properties;
static VkDeviceSize granularity;
static VkDeviceSize atom_size;

uint32_t emp_gpu_allocation_count(void)
{
    return allocation_count;
}

uint64_t emp_gpu_reserved_memory(void)
{
    uint64_t bytes = 0;
    for (size_t i = 0; i < BLOCKS_MAX; i++) {
        bytes += blocks[i].size;
    }
    return bytes;
}

void emp_gpu_memory_start(void)
{
    VkPhysicalDeviceProperties device;
    emp_vk.GetPhysicalDeviceProperties(emp_gpu_device()->physical_device, &device);
    emp_vk.GetPhysicalDeviceMemoryProperties(emp_gpu_device()->physical_device, &properties);
    granularity = device.limits.bufferImageGranularity;
    atom_size = device.limits.nonCoherentAtomSize;
}

static VkMemoryPropertyFlags type_flags(uint32_t type)
{
    return properties.memoryTypes[type].propertyFlags;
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
    if ((type_flags(block->type) & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0U) {
        result = emp_gpu_check(emp_vk.MapMemory(device, block->memory, 0, VK_WHOLE_SIZE, 0, &block->data),
                               "vkMapMemory");
    }
    return result == EMP_OK ? emp_gpu_heap_create(block->size, granularity, &block->heap) : result;
}

/* Returns a free place. If there is none, a block without objects loses its place: it can have a different memory type. Returns
 * BLOCKS_MAX if all blocks have objects. */
static size_t find_place(void)
{
    size_t place = BLOCKS_MAX;
    for (size_t i = 0; i < BLOCKS_MAX; i++) {
        if (blocks[i].memory == VK_NULL_HANDLE) {
            return i;
        }
        place = emp_gpu_heap_used(blocks[i].heap) == 0U ? i : place;
    }
    if (place < BLOCKS_MAX) {
        destroy_block(&blocks[place]);
    }
    return place;
}

/* A small app needs little memory, and an app with many images gets a small number of blocks. */
static VkDeviceSize next_block_size(uint32_t type, VkDeviceSize object_size)
{
    if (object_size > BLOCK_SIZE_MAX) {
        return object_size;
    }
    VkDeviceSize size = BLOCK_SIZE_MIN;
    for (size_t i = 0; i < BLOCKS_MAX; i++) {
        const bool counts = blocks[i].memory != VK_NULL_HANDLE && blocks[i].type == type;
        size = counts && size < BLOCK_SIZE_MAX ? size * 2U : size;
    }
    while (size < object_size) {
        size *= 2U;
    }
    return size;
}

/* Makes a block for a minimum of size bytes and writes its index. */
static emp_result_t make_block(uint32_t type, VkDeviceSize size, size_t *index)
{
    const size_t place = find_place();
    if (place == BLOCKS_MAX) {
        emp_log(EMP_LOG_ERROR, "The GPU memory is full: all %d blocks are in use.", (int)BLOCKS_MAX);
        return EMP_ERROR_LIMIT_REACHED;
    }
    blocks[place] = (block_t){.type = type, .size = next_block_size(type, size)};
    const emp_result_t result = fill_block(&blocks[place]);
    if (result != EMP_OK) {
        destroy_block(&blocks[place]);
        return result;
    }
    *index = place;
    return EMP_OK;
}

static emp_result_t take_from(size_t index, const VkMemoryRequirements *requirements, emp_gpu_range_kind_t kind,
                              emp_gpu_memory_t *memory)
{
    const block_t *block = &blocks[index];
    emp_gpu_range_t range;
    const emp_result_t result =
        emp_gpu_heap_take(block->heap, requirements->size, requirements->alignment, kind, &range);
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

/* Takes a range from a block of this type. Makes a new block if necessary. */
static emp_result_t take_type(uint32_t type, VkMemoryRequirements requirements, emp_gpu_range_kind_t kind,
                              emp_gpu_memory_t *memory)
{
    emp_gpu_memory_fit_atoms(&requirements, type_flags(type), atom_size);
    for (size_t i = 0; i < BLOCKS_MAX; i++) {
        if (blocks[i].memory != VK_NULL_HANDLE && blocks[i].type == type &&
            take_from(i, &requirements, kind, memory) == EMP_OK) {
            return EMP_OK;
        }
    }
    size_t new_block = 0;
    const emp_result_t result = make_block(type, requirements.size, &new_block);
    return result == EMP_OK ? take_from(new_block, &requirements, kind, memory) : result;
}

emp_result_t emp_gpu_memory_take(const VkMemoryRequirements *requirements, emp_gpu_memory_kind_t kind,
                                 emp_gpu_memory_t *memory)
{
    *memory = (emp_gpu_memory_t){0};
    const emp_gpu_range_kind_t range_kind =
        kind == EMP_GPU_MEMORY_IMAGE ? EMP_GPU_RANGE_IMAGE : EMP_GPU_RANGE_BUFFER;
    uint32_t types = requirements->memoryTypeBits;
    uint32_t type = 0;
    emp_result_t result = EMP_ERROR_GPU;
    /* If the best type has no free memory, a different type is slower, but it works. */
    for (uint32_t i = 0; i < VK_MAX_MEMORY_TYPES && emp_gpu_memory_find_type(&properties, types, kind, &type); i++) {
        result = take_type(type, *requirements, range_kind, memory);
        if (result != EMP_ERROR_OUT_OF_MEMORY) {
            return result;
        }
        types &= ~(1U << type);
    }
    if (result == EMP_ERROR_GPU) {
        emp_log(EMP_LOG_ERROR, "The GPU has no memory of the necessary type.");
    }
    return result;
}

emp_result_t emp_gpu_memory_invalidate(const emp_gpu_memory_t *memory)
{
    if ((type_flags(blocks[memory->block].type) & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0U) {
        return EMP_OK;
    }
    const VkMappedMemoryRange range = {
        .sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
        .memory = memory->memory,
        .offset = memory->offset,
        .size = memory->range.size, /* emp_gpu_memory_take made it a multiple of atom_size. */
    };
    return emp_gpu_check(emp_vk.InvalidateMappedMemoryRanges(emp_gpu_device()->device, 1, &range),
                         "vkInvalidateMappedMemoryRanges");
}

void emp_gpu_memory_release(emp_gpu_memory_t *memory)
{
    if (memory->memory != VK_NULL_HANDLE) {
        block_t *block = &blocks[memory->block];
        const emp_result_t result = emp_gpu_heap_release(block->heap, memory->range);
        emp_assert(result == EMP_OK, "The GPU memory is reserved until this call.");
        /* The next large object usually has a different size, for example the image of a window that changes its size. */
        if (block->size > BLOCK_SIZE_MAX && emp_gpu_heap_used(block->heap) == 0U) {
            destroy_block(block);
        }
    }
    *memory = (emp_gpu_memory_t){0};
}

/* Only a debug build writes the ranges to the log. */
static void log_ranges(size_t index)
{
#ifndef NDEBUG
    emp_gpu_range_t range;
    for (size_t i = 0; emp_gpu_heap_range_at(blocks[index].heap, i, &range); i++) {
        emp_log(EMP_LOG_ERROR, "GPU memory was not released: %llu bytes at %llu in block %u.",
                (unsigned long long)range.size, (unsigned long long)range.offset, (unsigned int)index);
    }
#else
    (void)index;
#endif
}

void emp_gpu_memory_stop(void)
{
    bool is_released = true;
    for (size_t i = 0; i < BLOCKS_MAX; i++) {
        if (blocks[i].memory != VK_NULL_HANDLE) {
            is_released = is_released && emp_gpu_heap_used(blocks[i].heap) == 0U;
            log_ranges(i);
            destroy_block(&blocks[i]);
        }
    }
    allocation_count = 0;
    emp_assert(is_released, "All GPU objects are destroyed before the stop.");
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
    const emp_gpu_memory_kind_t kind =
        usage == VK_BUFFER_USAGE_TRANSFER_DST_BIT ? EMP_GPU_MEMORY_READ : EMP_GPU_MEMORY_WRITE;
    result = emp_gpu_memory_take(&requirements, kind, &buffer->memory);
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
