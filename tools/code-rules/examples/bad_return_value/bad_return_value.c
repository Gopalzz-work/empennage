/* Rule 7: the caller checks each return value, also if it calls through a Vulkan function pointer. */

#include <stdio.h>
#include <vulkan/vulkan_core.h>

static int save(int value)
{
    return value > 0 ? 0 : -1;
}

void emp_example_ignore(PFN_vkDeviceWaitIdle wait_idle, VkDevice device);

void emp_example_ignore(PFN_vkDeviceWaitIdle wait_idle, VkDevice device)
{
    (void)save(1);
    (void)wait_idle(device);
    save(1);
    puts("text");
    wait_idle(device);
}
