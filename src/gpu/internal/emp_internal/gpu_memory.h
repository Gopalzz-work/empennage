/* The rules for the memory types of Vulkan. The functions call no Vulkan function, thus a test can check the rules for
 * GPUs that the computer does not have. */

#ifndef EMP_INTERNAL_GPU_MEMORY_H
#define EMP_INTERNAL_GPU_MEMORY_H

#include <emp_internal/gpu.h>

typedef enum emp_gpu_memory_kind {
    EMP_GPU_MEMORY_IMAGE, /* The GPU reads and writes it. */
    EMP_GPU_MEMORY_WRITE, /* The CPU writes it and the GPU reads it. The GPU sees each change without a flush. */
    EMP_GPU_MEMORY_READ   /* The GPU writes it and the CPU reads it */
} emp_gpu_memory_kind_t;

/* Finds the best memory type. Bit i of permitted_types permits the type i. Returns false if no type is usable.
 * If the GPU and the CPU share the memory, one type is usually the best one for more than one kind. */
bool emp_gpu_memory_find_type(const VkPhysicalDeviceMemoryProperties *properties, uint32_t permitted_types,
                              emp_gpu_memory_kind_t kind, uint32_t *type);

/* Vulkan makes non-coherent memory visible to the CPU only in full units of atom_size bytes (nonCoherentAtomSize). For a
 * type with such memory, this function increases the size and the alignment, so that no unit contains two objects. */
void emp_gpu_memory_fit_atoms(VkMemoryRequirements *requirements, VkMemoryPropertyFlags flags, VkDeviceSize atom_size);

#endif
