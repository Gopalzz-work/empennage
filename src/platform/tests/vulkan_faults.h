/* Errors of single Vulkan functions, for the Vulkan library for tests */

#ifndef EMP_TEST_VULKAN_FAULTS_H
#define EMP_TEST_VULKAN_FAULTS_H

#include "vulkan_spy.h"

typedef VKAPI_ATTR VkResult(VKAPI_CALL *make_surface_fn_t)(VkInstance instance, const void *info,
                                                           const VkAllocationCallbacks *allocator,
                                                           VkSurfaceKHR *surface);

/* Returns true if this call must return the error of the test, and writes the error. All functions that make a surface have
 * the name "vkCreateSurface". */
bool vulkan_fault(const char *function, VkResult *result);

/* Keeps the address of the real function and returns the function of vulkan_faults.c. If there is none, it returns the real
 * function. */
PFN_vkVoidFunction vulkan_fault_replace(const char *name, PFN_vkVoidFunction function);

/* Returns the data that the test and the library share. The library exports it. */
vulkan_spy_t *emp_test_vulkan_spy(void);

#endif
