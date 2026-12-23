/* The choice of the memory type, for GPUs that this computer does not have. */

#include <emp_internal/gpu_memory.h>
#include <empennage/testkit.h>

enum {
    LOCAL = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
    VISIBLE = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
    COHERENT = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
    CACHED = VK_MEMORY_PROPERTY_HOST_CACHED_BIT,
    AMD_COHERENT = VK_MEMORY_PROPERTY_DEVICE_COHERENT_BIT_AMD,
    NO_TYPE = 99
};

/* A GPU with its own memory. The CPU sees a part of it. */
static const VkPhysicalDeviceMemoryProperties own_memory = {
    .memoryTypeCount = 5,
    .memoryTypes = {{LOCAL, 0},
                    {VISIBLE | COHERENT, 1},
                    {LOCAL | VISIBLE | COHERENT, 0},
                    {VISIBLE | COHERENT | CACHED, 1},
                    /* A program can use this type only after it enables a feature of the device. */
                    {LOCAL | VISIBLE | COHERENT | CACHED | AMD_COHERENT, 0}},
};

/* A GPU that shares the memory with the CPU. The cached type is not coherent, as on many ARM computers. */
static const VkPhysicalDeviceMemoryProperties shared_memory = {
    .memoryTypeCount = 2,
    .memoryTypes = {{LOCAL | VISIBLE | COHERENT, 0}, {LOCAL | VISIBLE | CACHED, 0}},
};

static uint32_t find(const VkPhysicalDeviceMemoryProperties *properties, uint32_t permitted_types,
                     emp_gpu_memory_kind_t kind)
{
    uint32_t type = NO_TYPE;
    return emp_gpu_memory_find_type(properties, permitted_types, kind, &type) ? type : (uint32_t)NO_TYPE;
}

static void check_types(void)
{
    emp_check(find(&own_memory, 0x1F, EMP_GPU_MEMORY_IMAGE) == 0U, "an image is in the memory of the GPU");
    emp_check(find(&own_memory, 0x1F, EMP_GPU_MEMORY_WRITE) == 2U, "the CPU writes to the memory of the GPU");
    emp_check(find(&own_memory, 0x1B, EMP_GPU_MEMORY_WRITE) == 1U, "without such a type, it writes to its own memory");
    emp_check(find(&own_memory, 0x1F, EMP_GPU_MEMORY_READ) == 3U, "the CPU reads from memory with a cache");
    emp_check(find(&own_memory, 0x12, EMP_GPU_MEMORY_IMAGE) == 1U, "an image can also be in a different memory");
    emp_check(find(&own_memory, 0x10, EMP_GPU_MEMORY_IMAGE) == (uint32_t)NO_TYPE,
              "a type that needs a feature is not usable");

    emp_check(find(&shared_memory, 0x3, EMP_GPU_MEMORY_IMAGE) == 0U &&
                  find(&shared_memory, 0x3, EMP_GPU_MEMORY_WRITE) == 0U,
              "images and buffers use the same type if the GPU and the CPU share the memory");
    emp_check(find(&shared_memory, 0x3, EMP_GPU_MEMORY_READ) == 1U, "the CPU can read from non-coherent memory");
    emp_check(find(&shared_memory, 0x2, EMP_GPU_MEMORY_WRITE) == (uint32_t)NO_TYPE,
              "the CPU does not write to non-coherent memory");
}

static void check_atoms(void)
{
    VkMemoryRequirements requirements = {.size = 65, .alignment = 16};
    emp_gpu_memory_fit_atoms(&requirements, VISIBLE | COHERENT, 64);
    emp_check(requirements.size == 65U && requirements.alignment == 16U, "coherent memory needs no change");
    emp_gpu_memory_fit_atoms(&requirements, LOCAL, 64);
    emp_check(requirements.size == 65U && requirements.alignment == 16U,
              "memory that the CPU does not see needs no change");
    emp_gpu_memory_fit_atoms(&requirements, VISIBLE | CACHED, 64);
    emp_check(requirements.size == 128U && requirements.alignment == 64U,
              "in non-coherent memory, a range has full units");
    requirements = (VkMemoryRequirements){.size = 128, .alignment = 256};
    emp_gpu_memory_fit_atoms(&requirements, VISIBLE | CACHED, 64);
    emp_check(requirements.size == 128U && requirements.alignment == 256U, "a larger alignment stays");
}

int main(void)
{
    check_types();
    check_atoms();
    return emp_check_exit_code();
}
