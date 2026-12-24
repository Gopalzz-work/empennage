#include <empennage/core.h>

#include <stddef.h>

static const char *const texts[] = {
    [EMP_OK] = "no error",
    [EMP_ERROR_ALREADY_STARTED] = "already started",
    [EMP_ERROR_NOT_STARTED] = "not started",
    [EMP_ERROR_OUT_OF_MEMORY] = "out of memory",
    [EMP_ERROR_NOT_SUPPORTED] = "not supported",
    [EMP_ERROR_INVALID_ARGUMENT] = "invalid argument",
    [EMP_ERROR_WRONG_THREAD] = "wrong thread",
    [EMP_ERROR_LIMIT_REACHED] = "limit reached",
    [EMP_ERROR_QUEUE_FULL] = "message queue full",
    [EMP_ERROR_FILE] = "file not readable",
    [EMP_ERROR_BAD_FORMAT] = "bad file format",
    [EMP_ERROR_SYSTEM] = "system error",
    [EMP_ERROR_NO_VULKAN] = "no GPU with Vulkan 1.3",
    [EMP_ERROR_GPU] = "GPU error",
    [EMP_ERROR_GPU_LOST] = "GPU driver reset",
};

const char *emp_result_text(emp_result_t result)
{
    const size_t index = (size_t)result;
    return index < sizeof(texts) / sizeof(texts[0]) ? texts[index] : "unknown error";
}
