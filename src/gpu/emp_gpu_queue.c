/* Submissions to the GPU. Each submission has a number, and a semaphore of Vulkan contains the number of the last one that
 * the GPU completed. */

#include "gpu_private.h"

static VkSemaphore completed;
static uint64_t last_submission;

emp_result_t emp_gpu_queue_start(void)
{
    last_submission = 0;
    const VkSemaphoreTypeCreateInfo type = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
        .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE,
    };
    const VkSemaphoreCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = &type,
    };
    return emp_gpu_check(emp_vk.CreateSemaphore(emp_gpu_device()->device, &info, NULL, &completed),
                         "vkCreateSemaphore");
}

void emp_gpu_queue_stop(void)
{
    if (completed != VK_NULL_HANDLE) {
        const VkDevice device = emp_gpu_device()->device;
        (void)emp_gpu_check(emp_vk.DeviceWaitIdle(device), "vkDeviceWaitIdle"); /* The stop continues after an error. */
        emp_vk.DestroySemaphore(device, completed, NULL);
        completed = VK_NULL_HANDLE;
    }
}

static emp_result_t wait_for(uint64_t submission)
{
    const VkSemaphoreWaitInfo info = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
        .semaphoreCount = 1,
        .pSemaphores = &completed,
        .pValues = &submission,
    };
    /* The wait has no time limit: if the GPU does not continue, its driver resets it and Vulkan returns an error. */
    const emp_result_t result =
        emp_gpu_check(emp_vk.WaitSemaphores(emp_gpu_device()->device, &info, UINT64_MAX), "vkWaitSemaphores");
    emp_gpu_messages_log();
    return result;
}

emp_result_t emp_gpu_wait(void)
{
    return wait_for(last_submission);
}

emp_result_t emp_gpu_queue_wait(void)
{
    const emp_result_t result =
        emp_gpu_check(emp_vk.DeviceWaitIdle(emp_gpu_device()->device), "vkDeviceWaitIdle"); /* There is one queue. */
    emp_gpu_messages_log();
    return result;
}

uint64_t emp_gpu_last_submission(void)
{
    return last_submission;
}

emp_result_t emp_gpu_completed_submission(uint64_t *submission)
{
    *submission = 0;
    return emp_gpu_check(emp_vk.GetSemaphoreCounterValue(emp_gpu_device()->device, completed, submission),
                         "vkGetSemaphoreCounterValue");
}

/* --- Commands --- */

emp_result_t emp_gpu_commands_create(emp_gpu_commands_t *commands)
{
    const emp_gpu_device_t *gpu = emp_gpu_device();
    const VkCommandPoolCreateInfo pool = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
        .queueFamilyIndex = gpu->queue_family,
    };
    const emp_result_t result =
        emp_gpu_check(emp_vk.CreateCommandPool(gpu->device, &pool, NULL, &commands->pool), "vkCreateCommandPool");
    if (result != EMP_OK) {
        return result;
    }
    const VkCommandBufferAllocateInfo buffer = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = commands->pool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1,
    };
    return emp_gpu_check(emp_vk.AllocateCommandBuffers(gpu->device, &buffer, &commands->buffer),
                         "vkAllocateCommandBuffers");
}

void emp_gpu_commands_destroy(emp_gpu_commands_t *commands)
{
    if (commands->pool != VK_NULL_HANDLE) {
        (void)emp_gpu_commands_wait(commands); /* After an error, the GPU does not use the commands. */
        emp_vk.DestroyCommandPool(emp_gpu_device()->device, commands->pool, NULL);
    }
    *commands = (emp_gpu_commands_t){0};
}

emp_result_t emp_gpu_commands_begin(emp_gpu_commands_t *commands)
{
    if (emp_gpu_is_lost()) {
        return EMP_ERROR_GPU_LOST;
    }
    emp_result_t result = emp_gpu_commands_wait(commands);
    if (result == EMP_OK) {
        result = emp_gpu_check(emp_vk.ResetCommandPool(emp_gpu_device()->device, commands->pool, 0),
                               "vkResetCommandPool");
    }
    if (result != EMP_OK) {
        return result;
    }
    const VkCommandBufferBeginInfo info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    return emp_gpu_check(emp_vk.BeginCommandBuffer(commands->buffer, &info), "vkBeginCommandBuffer");
}

emp_result_t emp_gpu_commands_submit(emp_gpu_commands_t *commands, emp_gpu_semaphores_t semaphores)
{
    if (emp_gpu_is_lost() ||
        emp_gpu_check(emp_vk.EndCommandBuffer(commands->buffer), "vkEndCommandBuffer") != EMP_OK) {
        emp_gpu_set_lost(true);
        return EMP_ERROR_GPU_LOST;
    }
    const VkCommandBufferSubmitInfo buffer = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
        .commandBuffer = commands->buffer,
    };
    const VkSemaphoreSubmitInfo wait = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
        .semaphore = semaphores.wait,
        .stageMask = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, /* The GPU draws before the window has a free image. */
    };
    const VkSemaphoreSubmitInfo signals[] = {
        {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore = completed,
            .value = last_submission + 1U,
            .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
        },
        {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore = semaphores.signal,
            .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
        },
    };
    const VkSubmitInfo2 submit = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
        .waitSemaphoreInfoCount = semaphores.wait != VK_NULL_HANDLE ? 1U : 0U,
        .pWaitSemaphoreInfos = &wait,
        .commandBufferInfoCount = 1,
        .pCommandBufferInfos = &buffer,
        .signalSemaphoreInfoCount = semaphores.signal != VK_NULL_HANDLE ? 2U : 1U,
        .pSignalSemaphoreInfos = signals,
    };
    const emp_result_t submitted =
        emp_gpu_check(emp_vk.QueueSubmit2(emp_gpu_device()->queue, 1, &submit, VK_NULL_HANDLE), "vkQueueSubmit2");
    if (submitted == EMP_OK) {
        last_submission++;
        commands->submission = last_submission;
    } else {
        emp_gpu_set_lost(true);
    }
    emp_gpu_messages_log();
    return submitted == EMP_OK ? EMP_OK : EMP_ERROR_GPU_LOST;
}

emp_result_t emp_gpu_commands_wait(const emp_gpu_commands_t *commands)
{
    return commands->submission > 0U ? wait_for(commands->submission) : EMP_OK;
}
