/* The textures of the images. draw_private.h defines how long the pixels of an image are valid.
 *
 * A small image gets a cell of a page. All cells of a page have the same size, thus a new image can always use the cell
 * of a removed image. A larger image gets its own texture. */

#include "draw_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>

#include <string.h>

enum {
    IMAGES_MAX = 2048,
    IMAGES_MIN = 64,     /* the places after the first image. Each growth doubles them, and they end at IMAGES_MAX. */
    BUCKETS_MAX = 512,
    PAGE_SIZE = 512,     /* the width and the height of a page in pixels */
    CELL_SIZE_MIN = 32,  /* pixels. The next kinds of cells have 64 and 128 pixels. */
    CELL_KINDS = 3,
    CELLS_MAX = (PAGE_SIZE / CELL_SIZE_MIN) * (PAGE_SIZE / CELL_SIZE_MIN), /* in one page */
    PAGES_MAX = IMAGES_MAX / 16, /* for each kind. A page with the largest cells has 16 of them. */
    LARGE_IMAGES_MAX = 512,      /* the images with an own texture. The gpu module has 1024 textures. */
    KEEP_FRAMES = 600            /* the number of frames that the memory for the pixels of an animation stays */
};

static const uint64_t large_bytes_max = 256U * 1024U * 1024U;
static const VkFormat pixel_format = VK_FORMAT_R8G8B8A8_UNORM;

typedef struct page {
    emp_gpu_texture_t *texture; /* NULL: this place is free. */
    uint32_t used[CELLS_MAX / 32]; /* one bit for each cell */
    uint32_t used_count;
} page_t;

typedef struct image {
    const void *source; /* the variable or the path of the file. NULL: this place is free. */
    char *path;         /* the memory for the path of a file */
    bool is_file;
    bool is_valid;          /* The texture has the pixels of the source. */
    lv_image_dsc_t content; /* the descriptor of a variable when the store read it */
    uint32_t hash;
    uint32_t next; /* the index of the next image in the bucket, plus 1. 0: this one is the last. */
    uint32_t last_frame; /* the last frame that used the image */
    uint64_t last_use;
    emp_draw_pixels_t pixels;
    emp_gpu_texture_t *texture; /* the own texture of a large image */
    page_t *page;               /* the page of a small image */
    uint32_t cell;
} image_t;

static image_t *images;         /* NULL until the first image. A growth can move the memory, thus keep no pointer to an image. */
static uint32_t image_capacity; /* the number of places in images */
static uint32_t image_count;
static uint32_t buckets[BUCKETS_MAX]; /* the index of the first image, plus 1 */
static page_t pages[CELL_KINDS][PAGES_MAX];
static uint32_t large_count;
static uint64_t large_bytes;
static uint32_t frame_number;
static uint64_t use_count;
static uint32_t release_pixels_frame; /* The memory for pixels stays until this frame. */
static bool has_unused; /* An image is not valid, or a page is empty. */

/* --- Search --- */

static uint32_t hash_of(const void *source, bool is_file)
{
    static const uint32_t factor = 16777619U;
    uint32_t hash = 2166136261U;
    if (!is_file) {
        const uint64_t address = (uintptr_t)source;
        hash = (hash ^ (uint32_t)(address >> 4U)) * factor;
        return (hash ^ (uint32_t)(address >> 32U)) * factor;
    }
    const char *path = source;
    const size_t length = strlen(path);
    for (size_t i = 0; i < length; i++) {
        hash = (hash ^ (unsigned char)path[i]) * factor;
    }
    return hash;
}

static image_t *find(const void *source, bool is_file, uint32_t hash)
{
    uint32_t index = buckets[hash % BUCKETS_MAX];
    for (size_t i = 0; i < image_capacity && index != 0U; i++) {
        image_t *image = &images[index - 1U];
        if (image->hash == hash && image->is_file == is_file &&
            (is_file ? strcmp(image->source, source) == 0 : image->source == source)) {
            return image;
        }
        index = image->next;
    }
    return NULL;
}

/* The descriptor of a variable can be a different image now. */
static bool has_same_content(const image_t *image)
{
    if (image->is_file) {
        return true;
    }
    const lv_image_dsc_t *old = &image->content;
    const lv_image_dsc_t *new = image->source;
    return old->data == new->data && old->data_size == new->data_size && old->header.w == new->header.w &&
           old->header.h == new->header.h && old->header.cf == new->header.cf &&
           old->header.stride == new->header.stride && old->header.flags == new->header.flags;
}

/* --- Places in the textures --- */

static uint32_t cell_size(size_t kind)
{
    return (uint32_t)CELL_SIZE_MIN << kind;
}

/* Returns the kind of the smallest cell for the image, or CELL_KINDS if it is too large. */
static size_t cell_kind(uint32_t width, uint32_t height)
{
    size_t kind = 0;
    while (kind < CELL_KINDS && (width > cell_size(kind) || height > cell_size(kind))) {
        kind++;
    }
    return kind;
}

static emp_result_t create_texture(uint32_t width, uint32_t height, emp_gpu_texture_t **texture)
{
    return emp_gpu_texture_create(
        &(emp_gpu_texture_desc_t){.width = width, .height = height, .format = pixel_format}, texture);
}

static void release_place(image_t *image)
{
    if (image->page != NULL) {
        image->page->used[image->cell / 32U] &= ~(1U << (image->cell % 32U));
        image->page->used_count--;
        has_unused = has_unused || image->page->used_count == 0U;
    }
    if (image->texture != NULL) {
        emp_gpu_texture_destroy(image->texture);
        large_count--;
        large_bytes -= (uint64_t)image->pixels.width * image->pixels.height * 4U;
    }
    image->page = NULL;
    image->texture = NULL;
    image->pixels = (emp_draw_pixels_t){0};
}

/* Returns the first page with a free cell. If there is none, it returns a page without a texture. */
static page_t *find_page(size_t kind, uint32_t cell_count)
{
    page_t *free_page = NULL;
    for (size_t i = 0; i < PAGES_MAX; i++) {
        page_t *page = &pages[kind][i];
        if (page->texture != NULL && page->used_count < cell_count) {
            return page;
        }
        if (page->texture == NULL && free_page == NULL) {
            free_page = page;
        }
    }
    return free_page;
}

static emp_result_t take_cell(image_t *image, size_t kind)
{
    const uint32_t cells_in_row = PAGE_SIZE / cell_size(kind);
    const uint32_t cell_count = cells_in_row * cells_in_row;
    page_t *page = find_page(kind, cell_count);
    if (page == NULL) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    if (page->texture == NULL) {
        const emp_result_t result = create_texture(PAGE_SIZE, PAGE_SIZE, &page->texture);
        if (result != EMP_OK) {
            return result;
        }
    }
    uint32_t cell = 0;
    while (cell + 1U < cell_count && (page->used[cell / 32U] & (1U << (cell % 32U))) != 0U) {
        cell++;
    }
    page->used[cell / 32U] |= 1U << (cell % 32U);
    page->used_count++;
    image->page = page;
    image->cell = cell;
    image->pixels.texture = page->texture;
    image->pixels.x = cell % cells_in_row * cell_size(kind);
    image->pixels.y = cell / cells_in_row * cell_size(kind);
    return EMP_OK;
}

/* --- Images --- */

static void remove_image(image_t *image)
{
    uint32_t *link = &buckets[image->hash % BUCKETS_MAX];
    const uint32_t number = (uint32_t)(image - images) + 1U;
    for (size_t i = 0; i < image_capacity && *link != number; i++) {
        link = &images[*link - 1U].next;
    }
    *link = image->next;
    release_place(image);
    emp_free(image->path);
    *image = (image_t){0};
    image_count--;
}

/* Removes the image with the oldest use. Returns false if there is none. */
static bool remove_oldest(bool only_large)
{
    image_t *oldest = NULL;
    for (size_t i = 0; i < image_capacity; i++) {
        image_t *image = &images[i];
        if (image->source != NULL && (!only_large || image->texture != NULL) &&
            (oldest == NULL || image->last_use < oldest->last_use)) {
            oldest = image;
        }
    }
    if (oldest != NULL) {
        remove_image(oldest);
    }
    return oldest != NULL;
}

/* The buckets have indexes and not pointers, thus they stay correct. Returns false if there is no memory. */
static bool grow(void)
{
    const uint32_t capacity = image_capacity == 0U ? (uint32_t)IMAGES_MIN : image_capacity * 2U;
    image_t *larger = emp_realloc(images, capacity * sizeof(*larger));
    if (larger == NULL) {
        return false;
    }
    (void)memset(larger + image_capacity, 0, (capacity - image_capacity) * sizeof(*larger));
    images = larger;
    image_capacity = capacity;
    return true;
}

/* Makes a free place in the table. If the table cannot grow, a new image replaces the one with the oldest use. */
static bool make_place(void)
{
    if (image_count < image_capacity || (image_capacity < IMAGES_MAX && grow())) {
        return true;
    }
    return remove_oldest(false);
}

static image_t *add_image(const void *source, bool is_file, uint32_t hash)
{
    if (!make_place()) {
        emp_log(EMP_LOG_ERROR, "There is no memory for the table of images.");
        return NULL;
    }
    char *path = NULL;
    if (is_file) {
        const size_t size = strlen(source) + 1U;
        path = emp_alloc(size);
        if (path == NULL) {
            return NULL;
        }
        (void)memcpy(path, source, size);
        source = path;
    }
    size_t place = 0;
    while (place + 1U < image_capacity && images[place].source != NULL) {
        place++;
    }
    uint32_t *bucket = &buckets[hash % BUCKETS_MAX];
    images[place] = (image_t){.source = source, .path = path, .is_file = is_file, .hash = hash, .next = *bucket};
    *bucket = (uint32_t)place + 1U;
    image_count++;
    return &images[place];
}

static emp_result_t take_own_texture(image_t *image, uint32_t width, uint32_t height)
{
    const uint64_t bytes = (uint64_t)width * height * 4U;
    bool has_space = large_count < LARGE_IMAGES_MAX && large_bytes + bytes <= large_bytes_max;
    for (size_t i = 0; i < LARGE_IMAGES_MAX && !has_space; i++) {
        /* An image above the limit gets its texture if it is the only one. */
        has_space = !remove_oldest(true) || (large_count < LARGE_IMAGES_MAX && large_bytes + bytes <= large_bytes_max);
    }
    const emp_result_t result = create_texture(width, height, &image->texture);
    if (result == EMP_OK) {
        large_count++;
        large_bytes += bytes;
        image->pixels.texture = image->texture;
    }
    return result;
}

/* An image with the same size keeps its place. Thus an animation does not allocate memory in each frame. */
static emp_result_t take_place(image_t *image, const emp_draw_source_pixels_t *source)
{
    if (image->pixels.texture != NULL && image->pixels.width == source->width &&
        image->pixels.height == source->height) {
        return EMP_OK;
    }
    release_place(image);
    const size_t kind = cell_kind(source->width, source->height);
    const emp_result_t result = kind < CELL_KINDS ? take_cell(image, kind)
                                                  : take_own_texture(image, source->width, source->height);
    if (result == EMP_OK) {
        image->pixels.width = source->width;
        image->pixels.height = source->height;
    }
    return result;
}

/* No pass is active. */
static bool load(image_t *image)
{
    emp_draw_source_pixels_t source;
    if (!emp_draw_read_source(image->source, &source) || take_place(image, &source) != EMP_OK) {
        return false;
    }
    if (!image->is_file) {
        image->content = *(const lv_image_dsc_t *)image->source;
    }
    image->pixels.has_color = source.has_color;
    const VkRect2D area = {
        .offset = {(int32_t)image->pixels.x, (int32_t)image->pixels.y},
        .extent = {source.width, source.height},
    };
    emp_gpu_texture_t *texture = image->page != NULL ? image->page->texture : image->texture;
    return emp_gpu_texture_write(texture, area, source.bytes, (size_t)source.width * 4U) == EMP_OK;
}

const emp_draw_pixels_t *emp_draw_find_image(emp_draw_frame_t *frame, const void *source, bool can_change)
{
    const bool is_file = lv_image_src_get_type(source) == LV_IMAGE_SRC_FILE;
    const uint32_t hash = hash_of(source, is_file);
    image_t *image = find(source, is_file, hash);
    use_count++;
    if (image != NULL && image->is_valid && has_same_content(image) &&
        (!can_change || image->last_frame == frame_number)) {
        image->last_use = use_count;
        image->last_frame = frame_number;
        return &image->pixels;
    }

    emp_draw_pass_end(frame);
    if (image == NULL) {
        image = add_image(source, is_file, hash);
    } else {
        release_pixels_frame = frame_number + KEEP_FRAMES; /* The source changes, thus it can change again soon. */
    }
    if (image != NULL) {
        image->last_use = use_count;
        image->last_frame = frame_number;
        image->is_valid = load(image);
        has_unused = has_unused || !image->is_valid;
    }
    emp_draw_pass_resume(frame);
    return image != NULL && image->is_valid ? &image->pixels : NULL;
}

void emp_draw_forget_image(const void *source)
{
    if (source == NULL) {
        for (size_t i = 0; i < image_capacity; i++) {
            images[i].is_valid = false;
        }
        has_unused = true;
        return;
    }
    const bool is_file = lv_image_src_get_type(source) == LV_IMAGE_SRC_FILE;
    image_t *image = find(source, is_file, hash_of(source, is_file));
    if (image != NULL) {
        image->is_valid = false; /* The image keeps its place. If the next frame draws it, it reads the source again. */
        has_unused = true;
    }
}

/* --- End and stop --- */

static void release_empty_pages(void)
{
    for (size_t kind = 0; kind < CELL_KINDS; kind++) {
        for (size_t i = 0; i < PAGES_MAX; i++) {
            if (pages[kind][i].used_count == 0U) {
                emp_gpu_texture_destroy(pages[kind][i].texture);
                pages[kind][i].texture = NULL;
            }
        }
    }
}

static void release_unused(void)
{
    for (size_t i = 0; i < image_capacity; i++) {
        if (images[i].source != NULL && !images[i].is_valid) {
            remove_image(&images[i]);
        }
    }
    release_empty_pages();
    has_unused = false;
}

void emp_draw_image_store_end(void)
{
    if (has_unused) {
        release_unused();
    }
    if (frame_number >= release_pixels_frame) {
        emp_draw_release_source_pixels();
    }
    frame_number++;
}

void emp_draw_image_store_stop(void)
{
    emp_draw_forget_image(NULL);
    release_unused();
    emp_draw_release_source_pixels();
    emp_free(images);
    images = NULL;
    image_capacity = 0;
    frame_number = 0;
    release_pixels_frame = 0;
    use_count = 0;
}
