/* The glyph texture. It consists of pages, and each page is one texture of the GPU. A page fills row by row, and it loses
 * all of its images at one time. */

#include "glyph_texture.h"

#include <emp_internal/memory.h>

#include <string.h>

/* The limits. docs/renderers.md gives the reasons. */
enum {
    PAGES_MAX = 4,
    GLYPHS_MAX = 8192,
    BUCKET_COUNT = 4096 /* a power of 2 */
};

typedef struct page {
    emp_gpu_texture_t *texture; /* NULL: this place is free. */
    emp_glyph_format_t format;
    uint32_t width; /* texels */
    uint32_t height;
    uint32_t row_x; /* the first free texel of the last row */
    uint32_t row_y;
    uint32_t row_height;
    uint64_t last_use;
} page_t;

typedef struct entry {
    uintptr_t font; /* not a pointer, because the app can delete its font */
    uint32_t glyph;
    emp_glyph_format_t format;
    size_t next; /* the next entry of the bucket plus 1, or 0 */
    size_t page;
    bool is_permanent;
    uint64_t checked_frame; /* The image was correct in this frame. */
    uint64_t checksum;      /* only for an image that is not permanent */
    emp_texture_glyph_t image;
} entry_t;

static page_t pages[PAGES_MAX];
static entry_t *entries;
static size_t entry_count;
static size_t buckets[BUCKET_COUNT]; /* the first entry of each bucket plus 1, or 0 */
static uint64_t use_count;
static uint64_t frame_number;

emp_result_t emp_glyph_texture_start(void)
{
    entries = emp_alloc_zeroed(GLYPHS_MAX, sizeof(*entries));
    return entries != NULL ? EMP_OK : EMP_ERROR_OUT_OF_MEMORY;
}

void emp_glyph_texture_stop(void)
{
    for (size_t i = 0; i < PAGES_MAX; i++) {
        emp_gpu_texture_destroy(pages[i].texture);
        pages[i] = (page_t){0};
    }
    emp_free(entries);
    entries = NULL;
    entry_count = 0;
    (void)memset(buckets, 0, sizeof(buckets));
}

void emp_glyph_texture_end_frame(void)
{
    frame_number++;
}

/* --- Entries --- */

static size_t find_bucket(uintptr_t font, uint32_t glyph, emp_glyph_format_t format)
{
    uint64_t hash = (uint64_t)font * 31U + (uint64_t)format;
    hash = (hash * 65599U + glyph) * 0x9E3779B97F4A7C15U;
    return (size_t)(hash >> 32) % BUCKET_COUNT;
}

static entry_t *find_entry(const emp_glyph_key_t *key)
{
    const uintptr_t font = (uintptr_t)key->font;
    size_t next = buckets[find_bucket(font, key->glyph, key->format)];
    for (size_t i = 0; i < GLYPHS_MAX && next != 0U; i++) {
        entry_t *entry = &entries[next - 1U];
        if (entry->font == font && entry->glyph == key->glyph && entry->format == key->format) {
            return entry;
        }
        next = entry->next;
    }
    return NULL;
}

static void add_to_bucket(size_t index)
{
    entry_t *entry = &entries[index];
    size_t *bucket = &buckets[find_bucket(entry->font, entry->glyph, entry->format)];
    entry->next = *bucket;
    *bucket = index + 1U;
}

static const emp_texture_glyph_t *use(entry_t *entry)
{
    use_count++;
    pages[entry->page].last_use = use_count;
    entry->checked_frame = frame_number;
    return &entry->image;
}

const emp_texture_glyph_t *emp_glyph_texture_find(const emp_glyph_key_t *key)
{
    entry_t *entry = find_entry(key);
    const bool is_correct = entry != NULL && (entry->is_permanent || entry->checked_frame == frame_number);
    return is_correct ? use(entry) : NULL;
}

/* --- Pages --- */

/* The other entries move to the start of the list, thus all pointers to entries are invalid after this function. */
static void remove_page(size_t page)
{
    emp_gpu_texture_destroy(pages[page].texture);
    pages[page] = (page_t){0};
    (void)memset(buckets, 0, sizeof(buckets));
    size_t kept = 0;
    for (size_t i = 0; i < entry_count; i++) {
        if (entries[i].page != page) {
            entries[kept] = entries[i];
            add_to_bucket(kept);
            kept++;
        }
    }
    entry_count = kept;
}

void emp_glyph_texture_remove_format(emp_glyph_format_t format)
{
    for (size_t i = 0; i < PAGES_MAX; i++) {
        if (pages[i].texture != NULL && pages[i].format == format) {
            remove_page(i);
        }
    }
}

/* Removes the page that the text did not use for the longest time, and returns its index. */
static size_t remove_oldest_page(void)
{
    size_t oldest = 0;
    for (size_t i = 1; i < PAGES_MAX; i++) {
        const bool is_older = pages[oldest].texture == NULL || pages[i].last_use < pages[oldest].last_use;
        if (pages[i].texture != NULL && is_older) {
            oldest = i;
        }
    }
    remove_page(oldest);
    return oldest;
}

/* Returns the width of the image in texels. */
static uint32_t get_texel_width(const emp_texture_glyph_t *image)
{
    return image->is_subpixel ? image->width * 3U : image->width;
}

/* Reserves space after the last image of the page, or in a new row. */
static bool reserve_in_page(page_t *page, emp_texture_glyph_t *image)
{
    const uint32_t width = get_texel_width(image);
    const uint32_t height = image->height;
    const bool is_new_row = width > page->width - page->row_x;
    const uint32_t x = is_new_row ? 0U : page->row_x;
    const uint32_t y = is_new_row ? page->row_y + page->row_height : page->row_y;
    if (width > page->width || height > page->height - y) {
        return false;
    }
    page->row_height = is_new_row ? height : LV_MAX(page->row_height, height);
    page->row_x = x + width;
    page->row_y = y;
    image->texture = page->texture;
    image->x = x;
    image->y = y;
    return true;
}

/* Makes a page that has space for the image. */
static emp_result_t create_page(page_t *page, emp_glyph_format_t format, const emp_texture_glyph_t *image)
{
    page_t made = {
        .format = format,
        .width = LV_MAX(get_texel_width(image), (uint32_t)EMP_GLYPH_PAGE_SIZE),
        .height = LV_MAX(image->height, (uint32_t)EMP_GLYPH_PAGE_SIZE),
    };
    const emp_gpu_texture_desc_t desc = {
        .width = made.width,
        .height = made.height,
        .format = VK_FORMAT_R8_UNORM,
    };
    const emp_result_t result = emp_gpu_texture_create(&desc, &made.texture);
    if (result == EMP_OK) {
        *page = made;
    }
    return result;
}

/* Finds space for the image. If the texture is full, the oldest page makes space for a new one. */
static emp_result_t reserve(emp_glyph_format_t format, emp_texture_glyph_t *image, size_t *page)
{
    size_t free_page = PAGES_MAX;
    for (size_t i = 0; i < PAGES_MAX; i++) {
        if (pages[i].texture == NULL) {
            free_page = i;
        } else if (pages[i].format == format && reserve_in_page(&pages[i], image)) {
            *page = i;
            return EMP_OK;
        }
    }
    *page = free_page < PAGES_MAX ? free_page : remove_oldest_page();
    const emp_result_t result = create_page(&pages[*page], format, image);
    if (result != EMP_OK) {
        return result;
    }
    return reserve_in_page(&pages[*page], image) ? EMP_OK : EMP_ERROR_LIMIT_REACHED;
}

/* --- Images --- */

/* FNV-1a with 64 bits. Only the font of an app needs it, and its images are grayscale. */
static uint64_t calculate_checksum(const emp_glyph_image_t *image)
{
    uint64_t checksum = 0xCBF29CE484222325U;
    for (size_t row = 0; row < image->height; row++) {
        const uint8_t *pixels = image->pixels + row * image->stride;
        for (size_t x = 0; x < image->width; x++) {
            checksum = (checksum ^ pixels[x]) * 0x100000001B3U;
        }
    }
    return checksum;
}

emp_result_t emp_glyph_texture_add(emp_draw_frame_t *frame, const emp_glyph_key_t *key, const emp_glyph_image_t *image,
                                   bool is_permanent)
{
    const uint64_t checksum = is_permanent ? 0U : calculate_checksum(image);
    entry_t *entry = find_entry(key);
    if (entry != NULL && entry->checksum == checksum && entry->image.width == image->width &&
        entry->image.height == image->height) {
        entry->image.left = image->left;
        entry->image.top = image->top;
        (void)use(entry);
        return EMP_OK;
    }
    emp_draw_pass_end(frame);
    if (entry == NULL && entry_count == GLYPHS_MAX) {
        (void)remove_oldest_page();
    }
    emp_texture_glyph_t place = {
        .width = image->width,
        .height = image->height,
        .left = image->left,
        .top = image->top,
        .is_subpixel = image->is_subpixel,
    };
    size_t page = 0;
    emp_result_t result = reserve(key->format, &place, &page);
    if (result == EMP_OK) {
        const VkRect2D area = {{(int32_t)place.x, (int32_t)place.y}, {get_texel_width(&place), place.height}};
        result = emp_gpu_texture_write(place.texture, area, image->pixels, image->stride);
    }
    if (result != EMP_OK) {
        return result;
    }
    entry = find_entry(key); /* The entry can have a new position, or its page is removed. */
    const bool is_new = entry == NULL;
    entry = is_new ? &entries[entry_count] : entry;
    *entry = (entry_t){
        .font = (uintptr_t)key->font,
        .glyph = key->glyph,
        .format = key->format,
        .next = entry->next,
        .page = page,
        .is_permanent = is_permanent,
        .checksum = checksum,
        .image = place,
    };
    if (is_new) {
        add_to_bucket(entry_count);
        entry_count++;
    }
    (void)use(entry);
    return EMP_OK;
}
