/* The rules for the memory types. */

#include <emp_internal/gpu_memory.h>

/* A type with a different property is not usable: it needs a feature of the device, or it is for special images. */
static const VkMemoryPropertyFlags usable = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;

typedef struct rule {
    VkMemoryPropertyFlags needed;
    VkMemoryPropertyFlags better;
} rule_t;

static const rule_t rules[] = {
    [EMP_GPU_MEMORY_IMAGE] = {.better = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT},
    /* Vulkan guarantees such a type for each buffer. */
    [EMP_GPU_MEMORY_WRITE] = {.needed = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                              .better = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT},
    /* Without a cache, the CPU reads very slowly. */
    [EMP_GPU_MEMORY_READ] = {.needed = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
                             .better = VK_MEMORY_PROPERTY_HOST_CACHED_BIT},
};

bool emp_gpu_memory_find_type(const VkPhysicalDeviceMemoryProperties *properties, uint32_t permitted_types,
                              emp_gpu_memory_kind_t kind, uint32_t *type)
{
    const rule_t rule = rules[kind];
    bool found = false;
    /* Vulkan puts the faster types first. Thus the first type wins if two types are equally good. */
    for (uint32_t i = 0; i < properties->memoryTypeCount; i++) {
        const VkMemoryPropertyFlags flags = properties->memoryTypes[i].propertyFlags;
        if ((permitted_types & (1U << i)) == 0U || (flags & ~usable) != 0U || (flags & rule.needed) != rule.needed) {
            continue;
        }
        if ((flags & rule.better) != 0U) {
            *type = i;
            return true;
        }
        if (!found) {
            *type = i;
            found = true;
        }
    }
    return found;
}

void emp_gpu_memory_fit_atoms(VkMemoryRequirements *requirements, VkMemoryPropertyFlags flags, VkDeviceSize atom_size)
{
    if ((flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) == 0U || (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0U) {
        return;
    }
    requirements->size = (requirements->size + atom_size - 1U) / atom_size * atom_size;
    if (requirements->alignment < atom_size) {
        requirements->alignment = atom_size;
    }
}
