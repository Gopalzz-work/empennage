/* The messages of the Vulkan validation layer go to the log. The layer can call back on its own threads, but only the UI
 * thread can write to the log. Thus a message of a different thread waits in a slot. */

#include "gpu_private.h"

#include <emp_internal/log.h>
#include <emp_internal/render_driver.h>
#include <empennage/limits.h>

#include <stdio.h>

/* Changes the value from one state to a different state, or returns false if the value has a different state. This is
 * the only atomic operation that this file needs. MSVC supports <stdatomic.h> only as an experiment. */
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
typedef volatile long slot_state_t;

static bool change_state(slot_state_t *state, long from, long to)
{
    return _InterlockedCompareExchange(state, to, from) == from;
}
#else
#include <stdatomic.h>
typedef atomic_long slot_state_t;

static bool change_state(slot_state_t *state, long from, long to)
{
    long expected = from;
    return atomic_compare_exchange_strong(state, &expected, to);
}
#endif

enum {
    SLOT_COUNT = 16 /* If all slots are full, the next message is lost. The log then contains 16 others. */
};

enum { SLOT_FREE, SLOT_BUSY, SLOT_READY };

typedef struct message_slot {
    slot_state_t state;
    char text[EMP_LOG_MESSAGE_MAX];
} message_slot_t;

static message_slot_t slots[SLOT_COUNT];

static _Thread_local bool is_ui_thread;

static void log_message(const char *text)
{
    emp_log(EMP_LOG_ERROR, EMP_VALIDATION_PREFIX "%s", text);
}

static void keep_message(const char *text)
{
    for (size_t i = 0; i < SLOT_COUNT; i++) {
        if (change_state(&slots[i].state, SLOT_FREE, SLOT_BUSY)) {
            (void)snprintf(slots[i].text, sizeof(slots[i].text), "%s", text);
            (void)change_state(&slots[i].state, SLOT_BUSY, SLOT_READY);
            return;
        }
    }
}

void emp_gpu_messages_log(void)
{
    for (size_t i = 0; i < SLOT_COUNT; i++) {
        if (change_state(&slots[i].state, SLOT_READY, SLOT_BUSY)) {
            log_message(slots[i].text);
            (void)change_state(&slots[i].state, SLOT_BUSY, SLOT_FREE);
        }
    }
}

static VKAPI_ATTR VkBool32 VKAPI_CALL receive_message(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                                      VkDebugUtilsMessageTypeFlagsEXT types,
                                                      const VkDebugUtilsMessengerCallbackDataEXT *data,
                                                      void *user_data)
{
    (void)severity;
    (void)types;
    (void)user_data;
    const char *text = data->pMessage != NULL ? data->pMessage : "The message has no text.";
    if (is_ui_thread) {
        log_message(text); /* A breakpoint here shows the Vulkan call that caused the message. */
    } else {
        keep_message(text);
    }
    return VK_FALSE;
}

void emp_gpu_messages_start(void)
{
    is_ui_thread = true;
}

void emp_gpu_messages_stop(void)
{
    emp_gpu_messages_log();
    is_ui_thread = false;
}

VkDebugUtilsMessengerCreateInfoEXT emp_gpu_messenger_info(void)
{
    /* Messages of the type "general" come from the library and the drivers, for example about a damaged driver that the
     * device does not use. They are not about the calls of Empennage. */
    return (VkDebugUtilsMessengerCreateInfoEXT){
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity =
            VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = receive_message,
    };
}
