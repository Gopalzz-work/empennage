/* Shows the images of the software renderer in a Wayland window through shared memory (wl_shm). SDL3 can do this only with
 * OpenGL. SDL3 owns the connection, the surface and the size of the window. ADR-0014 has the reasons. */

#include "window_private.h"

#include <emp_internal/platform.h>

#include <SDL3/SDL.h>

#if defined(EMP_HAS_WAYLAND)

#include <emp_internal/log.h>
#include <emp_internal/memory.h>

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <wayland-client.h>

enum { BUFFERS = 2, PIXEL_SIZE = 4, NO_FILE = -1, TRIES_MAX = 100 };

/* One of the images that the window shows in turn */
typedef struct shared_buffer {
    struct wl_buffer *buffer;
    emp_window_t *window;
    uint8_t *pixels;
    int32_t first_row; /* The rows that are out of date. If there are none, first_row > last_row. */
    int32_t last_row;
    bool busy; /* The compositor reads the pixels. */
} shared_buffer_t;

struct emp_wayland_image {
    struct wl_surface *surface;
    uint8_t *memory; /* All buffers, one after the other */
    size_t memory_size;
    int32_t width;
    int32_t height;
    shared_buffer_t buffers[BUFFERS];
    const shared_buffer_t *shown; /* NULL before the first image */
};

/* The functions of libwayland-client. SDL3 also loads it while the program runs, thus an app starts without Wayland. */
typedef struct wayland_library {
    SDL_SharedObject *object;
    struct wl_proxy *(*make)(struct wl_proxy *proxy, uint32_t request, const struct wl_interface *interface,
                             uint32_t version, ...);
    void (*send)(struct wl_proxy *proxy, uint32_t request, ...);
    int (*add_listener)(struct wl_proxy *proxy, void (**functions)(void), void *data);
    void (*destroy)(struct wl_proxy *proxy);
    uint32_t (*get_version)(struct wl_proxy *proxy);
    void (*set_queue)(struct wl_proxy *proxy, struct wl_event_queue *queue);
    void *(*make_wrapper)(void *proxy);
    void (*destroy_wrapper)(void *wrapper);
    struct wl_event_queue *(*make_queue)(struct wl_display *display);
    void (*destroy_queue)(struct wl_event_queue *queue);
    int (*wait_for_events)(struct wl_display *display, struct wl_event_queue *queue);
    int (*flush)(struct wl_display *display);
    const struct wl_interface *registry_type;
    const struct wl_interface *shm_type;
    const struct wl_interface *pool_type;
    const struct wl_interface *buffer_type;
} wayland_library_t;

static wayland_library_t library;
static struct wl_display *connection; /* It belongs to SDL3. */
static struct wl_shm *shm;            /* NULL: images cannot use shared memory. */
static bool has_format;
static bool tried; /* emp_wayland_start ran already. */

/* --- Start and stop --- */

/* SDL3 returns each address as that of a function. These four are addresses of data. */
static const struct wl_interface *load_type(const char *name)
{
    const SDL_FunctionPointer address = SDL_LoadFunction(library.object, name);
    const struct wl_interface *type = NULL;
    _Static_assert(sizeof(type) == sizeof(address), "an address of data has the size of an address of a function");
    (void)memcpy(&type, &address, sizeof(type));
    return type;
}

static bool load_library(void)
{
    SDL_SharedObject *object = SDL_LoadObject("libwayland-client.so.0");
    if (object == NULL) {
        return false;
    }
    library.object = object;
    library.make = (struct wl_proxy * (*)(struct wl_proxy *, uint32_t, const struct wl_interface *, uint32_t, ...))
        SDL_LoadFunction(object, "wl_proxy_marshal_constructor_versioned");
    library.send = (void (*)(struct wl_proxy *, uint32_t, ...))SDL_LoadFunction(object, "wl_proxy_marshal");
    library.add_listener =
        (int (*)(struct wl_proxy *, void (**)(void), void *))SDL_LoadFunction(object, "wl_proxy_add_listener");
    library.destroy = (void (*)(struct wl_proxy *))SDL_LoadFunction(object, "wl_proxy_destroy");
    library.get_version = (uint32_t (*)(struct wl_proxy *))SDL_LoadFunction(object, "wl_proxy_get_version");
    library.set_queue =
        (void (*)(struct wl_proxy *, struct wl_event_queue *))SDL_LoadFunction(object, "wl_proxy_set_queue");
    library.make_wrapper = (void *(*)(void *))SDL_LoadFunction(object, "wl_proxy_create_wrapper");
    library.destroy_wrapper = (void (*)(void *))SDL_LoadFunction(object, "wl_proxy_wrapper_destroy");
    library.make_queue =
        (struct wl_event_queue * (*)(struct wl_display *)) SDL_LoadFunction(object, "wl_display_create_queue");
    library.destroy_queue = (void (*)(struct wl_event_queue *))SDL_LoadFunction(object, "wl_event_queue_destroy");
    library.wait_for_events = (int (*)(struct wl_display *, struct wl_event_queue *))SDL_LoadFunction(
        object, "wl_display_roundtrip_queue");
    library.flush = (int (*)(struct wl_display *))SDL_LoadFunction(object, "wl_display_flush");
    library.registry_type = load_type("wl_registry_interface");
    library.shm_type = load_type("wl_shm_interface");
    library.pool_type = load_type("wl_shm_pool_interface");
    library.buffer_type = load_type("wl_buffer_interface");
    return library.make != NULL && library.send != NULL && library.add_listener != NULL && library.destroy != NULL &&
           library.get_version != NULL && library.set_queue != NULL && library.make_wrapper != NULL &&
           library.destroy_wrapper != NULL && library.make_queue != NULL && library.destroy_queue != NULL &&
           library.wait_for_events != NULL && library.flush != NULL && library.registry_type != NULL &&
           library.shm_type != NULL && library.pool_type != NULL && library.buffer_type != NULL;
}

static void find_format(void *data, struct wl_shm *object, uint32_t format)
{
    (void)data;
    (void)object;
    has_format = has_format || format == WL_SHM_FORMAT_XRGB8888;
}

static void find_shm(void *data, struct wl_registry *registry, uint32_t name, const char *type, uint32_t version)
{
    (void)data;
    (void)version;
    static struct wl_shm_listener listener = {.format = find_format};
    if (shm != NULL || strcmp(type, "wl_shm") != 0) {
        return;
    }
    shm = (struct wl_shm *)library.make((struct wl_proxy *)registry, WL_REGISTRY_BIND, library.shm_type, 1U, name,
                                        library.shm_type->name, 1U, NULL);
    if (shm != NULL) {
        (void)library.add_listener((struct wl_proxy *)shm, (void (**)(void))&listener, NULL); /* It has no listener yet. */
    }
}

static void ignore_removal(void *data, struct wl_registry *registry, uint32_t name)
{
    (void)data;
    (void)registry;
    (void)name;
}

/* Asks the compositor for shared memory. The queue has no other events, thus no event function of SDL3 runs here. */
static void ask_for_shm(struct wl_event_queue *queue)
{
    static struct wl_registry_listener listener = {.global = find_shm, .global_remove = ignore_removal};
    struct wl_proxy *wrapper = library.make_wrapper(connection);
    if (wrapper == NULL) {
        return;
    }
    library.set_queue(wrapper, queue);
    struct wl_proxy *registry = library.make(wrapper, WL_DISPLAY_GET_REGISTRY, library.registry_type, 1U, NULL);
    library.destroy_wrapper(wrapper);
    if (registry == NULL) {
        return;
    }
    (void)library.add_listener(registry, (void (**)(void))&listener, NULL); /* It has no listener yet. */
    /* The first answer has the objects of the compositor, and the second one has the formats. */
    const bool complete = library.wait_for_events(connection, queue) >= 0 && shm != NULL &&
                          library.wait_for_events(connection, queue) >= 0 && has_format;
    library.destroy(registry);
    if (shm != NULL && !complete) {
        library.destroy((struct wl_proxy *)shm);
        shm = NULL;
    }
    if (shm != NULL) {
        library.set_queue((struct wl_proxy *)shm, NULL); /* SDL3 handles the events of the new buffers with its own events. */
    }
}

bool emp_wayland_start(void)
{
    if (tried) {
        return shm != NULL;
    }
    tried = true;
    connection = SDL_GetPointerProperty(SDL_GetGlobalProperties(), SDL_PROP_GLOBAL_VIDEO_WAYLAND_WL_DISPLAY_POINTER, NULL);
    if (connection != NULL && load_library()) {
        struct wl_event_queue *queue = library.make_queue(connection);
        if (queue != NULL) {
            ask_for_shm(queue);
            library.destroy_queue(queue);
        }
    }
    if (shm == NULL) {
        emp_log(EMP_LOG_WARNING, "The software renderer cannot use shared memory on this Wayland desktop. SDL3 shows the "
                                 "images, and it needs OpenGL.");
    }
    return shm != NULL;
}

void emp_wayland_stop(void)
{
    if (shm != NULL) {
        library.destroy((struct wl_proxy *)shm);
    }
    SDL_UnloadObject(library.object); /* It accepts NULL. */
    library = (wayland_library_t){0};
    connection = NULL;
    shm = NULL;
    has_format = false;
    tried = false;
}

/* --- Images --- */

/* The compositor reads the buffer no more. SDL3 calls this function while it handles its events. */
static void release_buffer(void *data, struct wl_buffer *buffer)
{
    (void)buffer;
    shared_buffer_t *shared = data;
    shared->busy = false;
    emp_software_show_again(shared->window);
}

static void delete_image(struct emp_wayland_image *image)
{
    for (size_t i = 0; i < BUFFERS; i++) {
        struct wl_proxy *buffer = (struct wl_proxy *)image->buffers[i].buffer;
        if (buffer != NULL) {
            library.send(buffer, WL_BUFFER_DESTROY);
            library.destroy(buffer);
        }
    }
    if (image->memory != NULL) {
        (void)munmap(image->memory, image->memory_size); /* It fails only for a wrong address. */
    }
    emp_free(image);
}

void emp_wayland_delete_image(emp_window_t *window)
{
    if (window->wayland_image != NULL) {
        delete_image(window->wayland_image);
        window->wayland_image = NULL;
    }
}

/* Returns a file that exists only in memory, or NO_FILE. The system reserves the memory now. Without this, a write into the
 * file ends the process if there is no memory. */
static int make_file(size_t size)
{
    const int file = memfd_create("empennage-window", MFD_CLOEXEC);
    int error = file >= 0 ? EINTR : errno;
    for (int i = 0; i < TRIES_MAX && error == EINTR; i++) { /* A signal can end the call. */
        error = posix_fallocate(file, 0, (off_t)size);
    }
    if (error == 0) {
        return file;
    }
    (void)SDL_SetError("There is no shared memory: %s", strerror(error));
    if (file >= 0) {
        (void)close(file);
    }
    return NO_FILE;
}

/* Divides the shared memory into the buffers. */
static bool make_buffers(emp_window_t *window, struct emp_wayland_image *image, int file)
{
    static struct wl_buffer_listener listener = {.release = release_buffer};
    struct wl_proxy *pool = library.make((struct wl_proxy *)shm, WL_SHM_CREATE_POOL, library.pool_type, 1U, NULL, file,
                                         (int32_t)image->memory_size);
    if (pool == NULL) {
        return SDL_SetError("libwayland-client has no memory");
    }
    const int32_t row_size = image->width * PIXEL_SIZE;
    bool complete = true;
    for (int32_t i = 0; i < BUFFERS && complete; i++) {
        const int32_t offset = i * row_size * image->height;
        struct wl_proxy *buffer =
            library.make(pool, WL_SHM_POOL_CREATE_BUFFER, library.buffer_type, 1U, NULL, offset, image->width,
                         image->height, row_size, (uint32_t)WL_SHM_FORMAT_XRGB8888);
        image->buffers[i] = (shared_buffer_t){.buffer = (struct wl_buffer *)buffer,
                                              .window = window,
                                              .pixels = image->memory + offset,
                                              .last_row = image->height - 1};
        complete = buffer != NULL &&
                   library.add_listener(buffer, (void (**)(void))&listener, &image->buffers[i]) == 0;
    }
    library.send(pool, WL_SHM_POOL_DESTROY); /* The buffers keep the memory. */
    library.destroy(pool);
    return complete || SDL_SetError("libwayland-client has no memory");
}

/* Returns NULL after an error. SDL_GetError has the reason. */
static struct emp_wayland_image *make_image(emp_window_t *window, int32_t width, int32_t height)
{
    const uint64_t size = (uint64_t)width * (uint64_t)height * PIXEL_SIZE * BUFFERS;
    if (size > INT32_MAX) {
        (void)SDL_SetError("The window is too large");
        return NULL;
    }
    struct emp_wayland_image *image = emp_alloc_zeroed(1, sizeof(*image));
    if (image == NULL) {
        (void)SDL_OutOfMemory(); /* It only sets the error. */
        return NULL;
    }
    const int file = make_file((size_t)size);
    if (file < 0) {
        emp_free(image);
        return NULL;
    }
    image->surface = SDL_GetPointerProperty(SDL_GetWindowProperties(window->system_window),
                                            SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, NULL);
    image->width = width;
    image->height = height;
    void *memory = mmap(NULL, (size_t)size, PROT_READ | PROT_WRITE, MAP_SHARED, file, 0);
    bool complete = memory != MAP_FAILED;
    if (complete) {
        image->memory = memory;
        image->memory_size = (size_t)size;
        complete = make_buffers(window, image, file);
    } else {
        (void)SDL_SetError("There is no shared memory: %s", strerror(errno));
    }
    (void)close(file); /* The mapping and the compositor keep the memory. */
    if (!complete) {
        delete_image(image);
        return NULL;
    }
    return image;
}

static void add_rows(shared_buffer_t *buffer, int32_t first_row, int32_t last_row)
{
    buffer->first_row = first_row < buffer->first_row ? first_row : buffer->first_row;
    buffer->last_row = last_row > buffer->last_row ? last_row : buffer->last_row;
}

/* Copies the rows that are out of date. The image of the display can have a different size than the window for a short
 * time. */
static void update_buffer(const struct emp_wayland_image *image, shared_buffer_t *buffer, const emp_software_image_t *source)
{
    const size_t source_row = (size_t)source->width * PIXEL_SIZE;
    const size_t target_row = (size_t)image->width * PIXEL_SIZE;
    const size_t length = source_row < target_row ? source_row : target_row;
    for (int32_t row = buffer->first_row; row <= buffer->last_row && row < source->height; row++) {
        (void)memcpy(buffer->pixels + (size_t)row * target_row, source->pixels + (size_t)row * source_row, length);
    }
    buffer->first_row = INT32_MAX;
    buffer->last_row = -1;
}

static void send_buffer(struct emp_wayland_image *image, shared_buffer_t *buffer, int32_t first_row, int32_t last_row)
{
    struct wl_proxy *surface = (struct wl_proxy *)image->surface;
    library.send(surface, WL_SURFACE_ATTACH, buffer->buffer, 0, 0);
    if (library.get_version(surface) >= WL_SURFACE_DAMAGE_BUFFER_SINCE_VERSION) {
        library.send(surface, WL_SURFACE_DAMAGE_BUFFER, 0, first_row, image->width, last_row - first_row + 1);
    } else { /* The old request has a different unit. */
        library.send(surface, WL_SURFACE_DAMAGE, 0, 0, INT32_MAX, INT32_MAX);
    }
    library.send(surface, WL_SURFACE_COMMIT);
    (void)library.flush(connection); /* If the compositor is slow, SDL3 sends the rest later. */
    buffer->busy = true;
    image->shown = buffer;
}

emp_show_result_t emp_wayland_show_rows(emp_window_t *window, const emp_software_image_t *source, int32_t first_row,
                                        int32_t last_row)
{
    int width = 0;
    int height = 0;
    if (!SDL_GetWindowSizeInPixels(window->system_window, &width, &height)) {
        return EMP_SHOW_FAILED;
    }
    /* A hidden window has no place for an image. When it becomes visible, SDL3 asks for all rows. */
    if (width <= 0 || height <= 0 || (SDL_GetWindowFlags(window->system_window) & SDL_WINDOW_HIDDEN) != 0U) {
        return EMP_SHOW_DONE;
    }
    struct emp_wayland_image *image = window->wayland_image;
    if (image == NULL || image->width != width || image->height != height) {
        emp_wayland_delete_image(window);
        image = make_image(window, width, height);
        window->wayland_image = image;
        if (image == NULL) {
            return EMP_SHOW_FAILED;
        }
        first_row = 0; /* The new buffers have no content. */
        last_row = height - 1;
    }
    last_row = last_row < height ? last_row : height - 1;
    shared_buffer_t *buffer = NULL;
    for (size_t i = 0; i < BUFFERS; i++) {
        if (first_row <= last_row) {
            add_rows(&image->buffers[i], first_row, last_row);
        }
        buffer = buffer == NULL && !image->buffers[i].busy ? &image->buffers[i] : buffer;
    }
    if (buffer == NULL) {
        return EMP_SHOW_WAITS;
    }
    if (first_row <= last_row) {
        update_buffer(image, buffer, source);
        send_buffer(image, buffer, first_row, last_row);
    }
    return EMP_SHOW_DONE;
}

uint8_t *emp_wayland_shown_image(const emp_window_t *window, int32_t *width, int32_t *height)
{
    const struct emp_wayland_image *image = window->wayland_image;
    if (image == NULL || image->shown == NULL) {
        return NULL;
    }
    *width = image->width;
    *height = image->height;
    return image->shown->pixels;
}

#else

/* This build has no headers of Wayland, thus SDL3 has no windows on it. An app with its own SDL3 can have them. */
bool emp_wayland_start(void)
{
    return false;
}

void emp_wayland_stop(void)
{
}

emp_show_result_t emp_wayland_show_rows(emp_window_t *window, const emp_software_image_t *source, int32_t first_row,
                                        int32_t last_row)
{
    (void)window;
    (void)source;
    (void)first_row;
    (void)last_row;
    return EMP_SHOW_FAILED;
}

void emp_wayland_delete_image(emp_window_t *window)
{
    (void)window;
}

uint8_t *emp_wayland_shown_image(const emp_window_t *window, int32_t *width, int32_t *height)
{
    (void)window;
    (void)width;
    (void)height;
    return NULL;
}

#endif
