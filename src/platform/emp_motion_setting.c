/* The setting of the system for reduced motion. SDL3 has no function for it. */

#include "window_private.h"

#if defined(_WIN32)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

bool emp_read_reduced_motion(void)
{
    BOOL has_animations = TRUE;
    /* After a failure, the value stays TRUE. */
    (void)SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &has_animations, 0);
    return has_animations == FALSE;
}

#elif defined(__linux__)

#include <SDL3/SDL.h>

/* The desktop portal supplies the settings through D-Bus. The program loads libdbus while it runs, as SDL3 does, thus a
 * build needs no D-Bus headers and a system without D-Bus has full motion. The declarations below are a part of the
 * stable interface of libdbus-1.so.3. */

typedef struct dbus_connection dbus_connection_t;
typedef struct dbus_message dbus_message_t;

/* The caller supplies the memory for DBusMessageIter, which has 14 or fewer pointers. */
typedef struct dbus_iterator {
    void *space[16];
} dbus_iterator_t;

typedef uint32_t dbus_bool_t;

enum {
    SESSION_BUS = 0,
    TYPE_END = 0,
    TYPE_BOOLEAN = 'b',
    TYPE_STRING = 's',
    TYPE_UINT32 = 'u',
    TYPE_VARIANT = 'v',
    REPLY_TIME_MAX = 300 /* milliseconds. The app starts later if the portal does not answer. */
};

/* The last argument of bus_get_private and send_and_wait is for a DBusError. NULL ignores the error. */
typedef struct dbus_library {
    dbus_connection_t *(*bus_get_private)(int bus, void *error);
    void (*set_exit_on_disconnect)(dbus_connection_t *connection, dbus_bool_t exits);
    void (*connection_close)(dbus_connection_t *connection);
    void (*connection_unref)(dbus_connection_t *connection);
    dbus_message_t *(*new_method_call)(const char *service, const char *path, const char *interface_name,
                                       const char *method);
    dbus_bool_t (*append_args)(dbus_message_t *message, int first_type, ...);
    dbus_message_t *(*send_and_wait)(dbus_connection_t *connection, dbus_message_t *message, int time_max, void *error);
    void (*message_unref)(dbus_message_t *message);
    dbus_bool_t (*iterator_init)(dbus_message_t *message, dbus_iterator_t *iterator);
    int (*get_type)(dbus_iterator_t *iterator);
    void (*open_variant)(dbus_iterator_t *iterator, dbus_iterator_t *content);
    void (*get_basic)(dbus_iterator_t *iterator, void *value);
} dbus_library_t;

/* The program never unloads the library, because libdbus keeps global data. */
static bool load_library(dbus_library_t *dbus)
{
    SDL_SharedObject *library = SDL_LoadObject("libdbus-1.so.3");
    if (library == NULL) {
        return false;
    }
    const struct {
        const char *name;
        void *target; /* the function pointer in the table */
    } functions[] = {
        {"dbus_bus_get_private", &dbus->bus_get_private},
        {"dbus_connection_set_exit_on_disconnect", &dbus->set_exit_on_disconnect},
        {"dbus_connection_close", &dbus->connection_close},
        {"dbus_connection_unref", &dbus->connection_unref},
        {"dbus_message_new_method_call", &dbus->new_method_call},
        {"dbus_message_append_args", &dbus->append_args},
        {"dbus_connection_send_with_reply_and_block", &dbus->send_and_wait},
        {"dbus_message_unref", &dbus->message_unref},
        {"dbus_message_iter_init", &dbus->iterator_init},
        {"dbus_message_iter_get_arg_type", &dbus->get_type},
        {"dbus_message_iter_recurse", &dbus->open_variant},
        {"dbus_message_iter_get_basic", &dbus->get_basic},
    };
    bool complete = true;
    for (size_t i = 0; i < sizeof(functions) / sizeof(functions[0]); i++) {
        const SDL_FunctionPointer function = SDL_LoadFunction(library, functions[i].name);
        (void)SDL_memcpy(functions[i].target, &function, sizeof(function));
        complete = complete && function != NULL;
    }
    return complete;
}

/* Without this check, libdbus can start a new bus with a separate program. */
static bool has_session_bus(void)
{
    const char *address = SDL_getenv("DBUS_SESSION_BUS_ADDRESS");
    if (address != NULL && address[0] != '\0') {
        return true;
    }
    const char *folder = SDL_getenv("XDG_RUNTIME_DIR");
    char path[256];
    if (folder == NULL) {
        return false;
    }
    const int length = SDL_snprintf(path, sizeof(path), "%s/bus", folder);
    return length > 0 && length < (int)sizeof(path) && SDL_GetPathInfo(path, NULL);
}

/* Reads a boolean or a number from the answer. */
static bool read_answer(const dbus_library_t *dbus, dbus_message_t *answer, uint32_t *value)
{
    dbus_iterator_t iterator;
    if (dbus->iterator_init(answer, &iterator) == 0U) {
        return false;
    }
    /* The portal puts the value into two variants. */
    for (int i = 0; i < 2 && dbus->get_type(&iterator) == TYPE_VARIANT; i++) {
        dbus_iterator_t content;
        dbus->open_variant(&iterator, &content);
        iterator = content;
    }
    const int type = dbus->get_type(&iterator);
    if (type != TYPE_BOOLEAN && type != TYPE_UINT32) {
        return false;
    }
    dbus->get_basic(&iterator, value); /* A boolean of D-Bus also has 32 bits. */
    return true;
}

/* Returns false if the desktop does not have the setting. */
static bool read_setting(const dbus_library_t *dbus, dbus_connection_t *connection, const char *group,
                         const char *key, uint32_t *value)
{
    dbus_message_t *question =
        dbus->new_method_call("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                              "org.freedesktop.portal.Settings", "Read");
    if (question == NULL) {
        return false;
    }
    dbus_message_t *answer = NULL;
    if (dbus->append_args(question, TYPE_STRING, &group, TYPE_STRING, &key, TYPE_END) != 0U) {
        answer = dbus->send_and_wait(connection, question, REPLY_TIME_MAX, NULL);
    }
    dbus->message_unref(question);
    if (answer == NULL) {
        return false;
    }
    const bool found = read_answer(dbus, answer, value);
    dbus->message_unref(answer);
    return found;
}

bool emp_read_reduced_motion(void)
{
    dbus_library_t dbus = {0};
    if (!has_session_bus() || !load_library(&dbus)) {
        return false;
    }
    dbus_connection_t *connection = dbus.bus_get_private(SESSION_BUS, NULL);
    if (connection == NULL) {
        return false;
    }
    dbus.set_exit_on_disconnect(connection, 0);
    uint32_t value = 0;
    bool is_reduced = false;
    if (read_setting(&dbus, connection, "org.freedesktop.appearance", "reduced-motion", &value)) {
        is_reduced = value == 1U;
    } else if (read_setting(&dbus, connection, "org.gnome.desktop.interface", "enable-animations", &value)) {
        is_reduced = value == 0U;
    }
    dbus.connection_close(connection);
    dbus.connection_unref(connection);
    return is_reduced;
}

#else

bool emp_read_reduced_motion(void)
{
    return false;
}

#endif
