/* The pipeline cache of Vulkan and its file, which keeps the compiled pipelines for the next start of the app.
 *
 * The first frame that needs a pipeline makes it, thus the file is written when the device stops. The Vulkan specification
 * does not tell a driver to survive damaged data. Thus the file starts with a header of Empennage, and the driver gets
 * the data only if the header has the correct values for this driver and this data. Without a file or a cache, the driver
 * compiles each pipeline: no error here stops the app. */

#include "gpu_private.h"

#include <emp_internal/file.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>

#include <string.h>

enum { FILE_SIZE_MAX = 64 * 1024 * 1024 }; /* bytes. The file of an app has less than 1 MB. */

/* All bytes belong to a member, thus memcmp can compare two headers. */
typedef struct header {
    char name[8]; /* The last character is the version of this format. */
    uint32_t pointer_size;
    uint32_t vendor;
    uint32_t device;
    uint32_t driver_version;
    uint8_t driver_id[VK_UUID_SIZE];
    uint64_t size; /* the bytes of the data, which comes after the header */
    uint64_t hash;
} header_t;

_Static_assert(sizeof(header_t) == 56, "The header has no padding.");

static char *file_path; /* NULL: the app wants no file. */
static VkPipelineCache cache;
static header_t file_header; /* The header of the file. All bytes are 0 if the file does not have correct data. */

/* FNV-1a. It finds damage, but it does not protect against an attacker. */
static uint64_t hash_of(const unsigned char *data, size_t size)
{
    uint64_t hash = 14695981039346656037U;
    for (size_t i = 0; i < size; i++) {
        hash = (hash ^ data[i]) * 1099511628211U;
    }
    return hash;
}

static header_t make_header(const unsigned char *data, size_t size)
{
    VkPhysicalDeviceProperties properties;
    emp_vk.GetPhysicalDeviceProperties(emp_gpu_device()->physical_device, &properties);
    header_t header = {
        .name = {'E', 'M', 'P', 'P', 'I', 'P', 'E', '1'},
        .pointer_size = sizeof(void *),
        .vendor = properties.vendorID,
        .device = properties.deviceID,
        .driver_version = properties.driverVersion,
        .size = size,
        .hash = hash_of(data, size),
    };
    (void)memcpy(header.driver_id, properties.pipelineCacheUUID, sizeof(header.driver_id));
    return header;
}

/* --- Start --- */

/* Returns the content of the file, or NULL. The caller releases it. */
static unsigned char *read_file(size_t *length)
{
    *length = 0;
    const emp_file_state_t state = emp_file_state(file_path);
    if (state.size <= sizeof(header_t) || state.size > FILE_SIZE_MAX) {
        return NULL;
    }
    unsigned char *content = emp_alloc((size_t)state.size);
    if (content != NULL && emp_file_read(file_path, (char *)content, (size_t)state.size, length) != EMP_OK) {
        emp_free(content);
        content = NULL;
    }
    return content;
}

/* Returns true if this driver wrote the data, and nobody changed it. It then fills file_header. */
static bool accept_content(const unsigned char *content, size_t length)
{
    if (content == NULL || length <= sizeof(header_t)) {
        return false;
    }
    const header_t expected = make_header(content + sizeof(header_t), length - sizeof(header_t));
    if (memcmp(content, &expected, sizeof(expected)) != 0) {
        return false;
    }
    file_header = expected;
    return true;
}

static VkResult create_cache(const unsigned char *data, size_t size)
{
    const VkPipelineCacheCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO,
        .initialDataSize = size,
        .pInitialData = data,
    };
    const VkResult result = emp_vk.CreatePipelineCache(emp_gpu_device()->device, &info, NULL, &cache);
    if (result != VK_SUCCESS) {
        cache = VK_NULL_HANDLE;
    }
    return result;
}

void emp_gpu_pipeline_cache_start(void)
{
    if (file_path == NULL) {
        return;
    }
    file_header = (header_t){0};
    size_t length = 0;
    unsigned char *content = read_file(&length);
    VkResult result = VK_ERROR_UNKNOWN;
    if (accept_content(content, length)) {
        result = create_cache(content + sizeof(header_t), length - sizeof(header_t));
    } else if (emp_file_state(file_path).exists) {
        emp_log(EMP_LOG_INFO, "The pipeline cache %s is damaged or from a different driver. The app makes a new one.",
                file_path);
    }
    emp_free(content);
    if (result != VK_SUCCESS) {
        file_header = (header_t){0};
        result = create_cache(NULL, 0);
    }
    if (result != VK_SUCCESS) {
        emp_log(EMP_LOG_WARNING, "The app does not use the pipeline cache %s: vkCreatePipelineCache returned the error %d.",
                file_path, (int)result);
    }
}

VkPipelineCache emp_gpu_pipeline_cache(void)
{
    return cache;
}

/* --- Stop --- */

/* Returns the header and the data of the driver as one block, or NULL. The caller releases it. */
static unsigned char *make_content(size_t *length)
{
    const VkDevice device = emp_gpu_device()->device;
    size_t size = 0;
    if (emp_vk.GetPipelineCacheData(device, cache, &size, NULL) != VK_SUCCESS || size == 0U ||
        size > FILE_SIZE_MAX - sizeof(header_t)) {
        return NULL;
    }
    unsigned char *content = emp_alloc(sizeof(header_t) + size);
    if (content == NULL) {
        return NULL;
    }
    unsigned char *data = content + sizeof(header_t);
    if (emp_vk.GetPipelineCacheData(device, cache, &size, data) != VK_SUCCESS) {
        emp_free(content);
        return NULL;
    }
    const header_t header = make_header(data, size);
    (void)memcpy(content, &header, sizeof(header));
    *length = sizeof(header) + size;
    return content;
}

static void write_file(void)
{
    size_t length = 0;
    unsigned char *content = make_content(&length);
    if (content == NULL) {
        emp_log(EMP_LOG_WARNING, "The driver gave no data for the pipeline cache %s.", file_path);
        return;
    }
    if (memcmp(content, &file_header, sizeof(file_header)) != 0) { /* The app made new pipelines. */
        if (emp_file_replace(file_path, content, length) != EMP_OK) {
            emp_log(EMP_LOG_WARNING, "The app cannot write the pipeline cache %s.", file_path);
        }
    }
    emp_free(content);
}

void emp_gpu_pipeline_cache_stop(void)
{
    if (cache == VK_NULL_HANDLE) {
        return;
    }
    /* The pipelines of a lost device can be the reason of the loss. */
    if (!emp_gpu_is_lost()) {
        write_file();
    }
    emp_vk.DestroyPipelineCache(emp_gpu_device()->device, cache, NULL);
    cache = VK_NULL_HANDLE;
}

/* --- Path --- */

void emp_gpu_pipeline_cache_set_file(const char *path)
{
    emp_free(file_path);
    file_path = NULL;
    if (path == NULL) {
        return;
    }
    const size_t size = strlen(path) + 1U;
    file_path = emp_alloc(size);
    if (file_path == NULL) {
        emp_log(EMP_LOG_WARNING, "The app does not use the pipeline cache %s: out of memory.", path);
        return;
    }
    (void)memcpy(file_path, path, size);
}
