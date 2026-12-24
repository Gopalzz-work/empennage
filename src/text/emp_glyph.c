/* Makes the glyph images and keeps the grayscale images in a cache. */

#include "font_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/text.h>

#include <string.h>

/* The limits of the cache. docs/fonts.md gives the reasons. */
enum {
    GLYPHS_MAX = 8192,
    CACHE_SIZE_MAX = 16 * 1024 * 1024, /* bytes */
    BUCKET_COUNT = 4096                /* a power of 2 */
};

static struct {
    glyph_t *buckets[BUCKET_COUNT];
    glyph_t *newest;
    glyph_t *oldest;
    size_t count;
    size_t size;
    uint64_t image_count;
    uint8_t *subpixels; /* the last image of emp_text_glyph_image with 3 bytes for each pixel */
    size_t subpixels_size;
} cache;

/* --- Cache --- */

static size_t find_bucket(const font_face_t *face, int32_t size, uint32_t index)
{
    uint32_t hash = (uint32_t)face->file * 31U + face->weight;
    hash = hash * 31U + (uint32_t)size;
    hash = (hash * 65599U + index) * 2654435761U;
    return (hash >> 16) % BUCKET_COUNT;
}

static void remove_from_list(glyph_t *glyph)
{
    if (glyph->newer != NULL) {
        glyph->newer->older = glyph->older;
    } else {
        cache.newest = glyph->older;
    }
    if (glyph->older != NULL) {
        glyph->older->newer = glyph->newer;
    } else {
        cache.oldest = glyph->newer;
    }
}

static void add_as_newest(glyph_t *glyph)
{
    glyph->newer = NULL;
    glyph->older = cache.newest;
    if (cache.newest != NULL) {
        cache.newest->newer = glyph;
    } else {
        cache.oldest = glyph;
    }
    cache.newest = glyph;
}

static size_t get_memory_size(const glyph_t *glyph)
{
    return sizeof(*glyph) + (size_t)glyph->width * glyph->height;
}

static void remove_oldest(void)
{
    glyph_t *glyph = cache.oldest;
    glyph_t **link = &cache.buckets[find_bucket(glyph->face, glyph->size, glyph->index)];
    for (size_t i = 0; i < GLYPHS_MAX && *link != glyph; i++) {
        link = &(*link)->next_in_bucket;
    }
    *link = glyph->next_in_bucket;
    remove_from_list(glyph);
    cache.count--;
    cache.size -= get_memory_size(glyph);
    emp_free(glyph);
}

static void add_to_cache(glyph_t *glyph)
{
    const size_t size = get_memory_size(glyph);
    while (cache.count > 0U && (cache.count >= GLYPHS_MAX || cache.size + size > CACHE_SIZE_MAX)) {
        remove_oldest();
    }
    glyph_t **bucket = &cache.buckets[find_bucket(glyph->face, glyph->size, glyph->index)];
    glyph->next_in_bucket = *bucket;
    *bucket = glyph;
    add_as_newest(glyph);
    cache.count++;
    cache.size += size;
}

/* --- Images --- */

static bool draw_glyph(font_face_t *face, int32_t size, uint32_t index, FT_Render_Mode mode)
{
    if (!emp_font_face_load(face, size, index)) {
        return false;
    }
    cache.image_count++;
    return FT_Render_Glyph(face->face->glyph, mode) == FT_Err_Ok;
}

static glyph_t *make_glyph(font_face_t *face, int32_t size, uint32_t index)
{
    const bool usable = draw_glyph(face, size, index, FT_RENDER_MODE_NORMAL);
    if (!usable) {
        emp_log(EMP_LOG_WARNING, "The font %s cannot draw glyph %u.", emp_font_files_get(face->file)->family,
                (unsigned)index);
    }
    const FT_GlyphSlot slot = face->face->glyph;
    const bool has_pixels = usable && slot->bitmap.buffer != NULL; /* A space has none. */
    const uint32_t width = has_pixels ? slot->bitmap.width : 0U;
    const uint32_t height = has_pixels ? slot->bitmap.rows : 0U;
    glyph_t *glyph = emp_alloc(sizeof(*glyph) + (size_t)width * height);
    if (glyph == NULL) {
        return NULL;
    }
    *glyph = (glyph_t){
        .face = face,
        .size = size,
        .index = index,
        .usable = usable,
        .advance = usable ? (int32_t)slot->linearHoriAdvance : 0,
        .left = usable ? slot->bitmap_left : 0,
        .top = usable ? slot->bitmap_top : 0,
        .width = width,
        .height = height,
        .pixels = (uint8_t *)(glyph + 1),
    };
    for (uint32_t row = 0; row < height; row++) {
        (void)memcpy(glyph->pixels + (size_t)row * width, slot->bitmap.buffer + (ptrdiff_t)row * slot->bitmap.pitch,
                     width);
    }
    return glyph;
}

const glyph_t *emp_glyph_get(font_face_t *face, int32_t size, uint32_t index)
{
    glyph_t *glyph = cache.buckets[find_bucket(face, size, index)];
    for (size_t i = 0; i < GLYPHS_MAX && glyph != NULL; i++) {
        if (glyph->index == index && glyph->size == size && glyph->face == face) {
            break;
        }
        glyph = glyph->next_in_bucket;
    }
    if (glyph != NULL) {
        if (glyph != cache.newest) {
            remove_from_list(glyph);
            add_as_newest(glyph);
        }
        return glyph;
    }
    glyph = make_glyph(face, size, index);
    if (glyph != NULL) {
        add_to_cache(glyph);
    }
    return glyph;
}

void emp_glyphs_stop(void)
{
    glyph_t *glyph = cache.newest;
    for (size_t i = 0; i < GLYPHS_MAX && glyph != NULL; i++) {
        glyph_t *older = glyph->older;
        emp_free(glyph);
        glyph = older;
    }
    emp_free(cache.subpixels);
    (void)memset(&cache, 0, sizeof(cache));
}

uint64_t emp_text_image_count(void)
{
    return cache.image_count;
}

/* --- Images for the draw module --- */

static emp_result_t reserve_subpixels(size_t size)
{
    if (size > cache.subpixels_size) {
        uint8_t *block = emp_realloc(cache.subpixels, size);
        if (block == NULL) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
        cache.subpixels = block;
        cache.subpixels_size = size;
    }
    return EMP_OK;
}

/* FreeType gives the coverage of the left, the middle and the right third of each pixel. */
static emp_result_t make_subpixel_image(font_face_t *face, int32_t size, uint32_t index, bool is_bgr,
                                        emp_glyph_image_t *image)
{
    if (!draw_glyph(face, size, index, FT_RENDER_MODE_LCD)) {
        return EMP_ERROR_BAD_FORMAT;
    }
    const FT_GlyphSlot slot = face->face->glyph;
    const bool has_pixels = slot->bitmap.buffer != NULL; /* A space has none. */
    const uint32_t width = has_pixels ? slot->bitmap.width / 3U : 0U;
    const uint32_t height = has_pixels ? slot->bitmap.rows : 0U;
    const size_t stride = (size_t)width * 3U;
    const emp_result_t result = reserve_subpixels(stride * height);
    if (result != EMP_OK) {
        return result;
    }
    for (uint32_t row = 0; row < height; row++) {
        const uint8_t *source = slot->bitmap.buffer + (ptrdiff_t)row * slot->bitmap.pitch;
        uint8_t *target = cache.subpixels + row * stride;
        for (size_t x = 0; x < stride; x += 3U) {
            target[x] = source[is_bgr ? x + 2U : x];
            target[x + 1U] = source[x + 1U];
            target[x + 2U] = source[is_bgr ? x : x + 2U];
        }
    }
    *image = (emp_glyph_image_t){
        .left = slot->bitmap_left,
        .top = slot->bitmap_top,
        .width = width,
        .height = height,
        .is_subpixel = true,
        .stride = stride,
        .pixels = cache.subpixels,
    };
    return EMP_OK;
}

emp_result_t emp_text_glyph_image(const lv_font_t *font, uint32_t glyph, emp_glyph_format_t format,
                                  emp_glyph_image_t *image)
{
    *image = (emp_glyph_image_t){0};
    uint32_t index = 0;
    int32_t size = 0;
    font_face_t *face = emp_text_face_of(font, glyph, &index, &size);
    if (face == NULL) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (format != EMP_GLYPH_GRAYSCALE) {
        return make_subpixel_image(face, size, index, format == EMP_GLYPH_SUBPIXEL_BGR, image);
    }
    const glyph_t *found = emp_glyph_get(face, size, index);
    if (found == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    *image = (emp_glyph_image_t){
        .left = found->left,
        .top = found->top,
        .width = found->width,
        .height = found->height,
        .stride = found->width,
        .pixels = found->pixels,
    };
    return EMP_OK;
}
