/* The LVGL fonts. LVGL measures and draws text through the functions of this file. */

#include "font_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/text.h>

#include <freetype/tttables.h>

#include <string.h>

enum {
    FONTS_MAX = 1024,
    REPLACEMENT_GLYPH = 0 /* The first glyph of Inter is a rectangle for a missing character. */
};

/* One LVGL font. The glyph number that LVGL sees has the file in the upper 16 bits, thus it stays valid when the app
 * adds a font. */
typedef struct text_font {
    lv_font_t lvgl;
    char family[EMP_FONT_FAMILY_MAX];
    uint32_t weight;
    int32_t size;
    font_face_t *faces[FONT_FILES_MAX]; /* the family, then the fallback fonts, then Inter */
    size_t face_count;
    font_face_t *inter; /* one of the faces. It has the replacement glyph. */
} text_font_t;

static text_font_t *fonts[FONTS_MAX];
static size_t font_count;
static bool limit_reported;

emp_result_t emp_text_start(const emp_config_t *config)
{
    (void)config;
    return emp_font_faces_start();
}

void emp_text_stop(void)
{
    for (size_t i = 0; i < font_count; i++) {
        emp_free(fonts[i]);
        fonts[i] = NULL;
    }
    font_count = 0;
    limit_reported = false;
    emp_glyphs_stop();
    emp_font_faces_stop();
}

/* --- Glyphs of a font --- */

/* These characters control the text and are never visible. The list is that of LVGL, which gives them no width, and the
 * variation selectors. */
static bool is_invisible(uint32_t letter)
{
    static const struct {
        uint32_t first;
        uint32_t last;
    } ranges[] = {
        {0x0000, 0x001F}, {0x007F, 0x009F}, {0x061C, 0x061C}, {0x115F, 0x1160}, {0x180B, 0x180E}, {0x200B, 0x200F},
        {0x2028, 0x202F}, {0x205F, 0x206F}, {0xFE00, 0xFE0F}, {0xFEFF, 0xFEFF}, {0xF8FF, 0xF8FF},
    };
    for (size_t i = 0; i < sizeof(ranges) / sizeof(ranges[0]); i++) {
        if (letter >= ranges[i].first && letter <= ranges[i].last) {
            return true;
        }
    }
    return false;
}

/* Finds the first face that has the character and can draw it. Returns NULL if there is none. */
static const glyph_t *find_glyph(const text_font_t *font, uint32_t letter, font_face_t **face)
{
    for (size_t i = 0; i < font->face_count; i++) {
        *face = font->faces[i];
        const FT_UInt index = FT_Get_Char_Index((*face)->face, letter);
        const glyph_t *glyph = index != 0U ? emp_glyph_get(*face, font->size, index) : NULL;
        if (glyph != NULL && glyph->usable) {
            return glyph;
        }
    }
    return NULL;
}

/* Returns the kerning in display pixels * 65536. */
static int64_t find_kerning(const text_font_t *font, font_face_t *face, uint32_t glyph, uint32_t next_letter)
{
    if (next_letter == 0U || is_invisible(next_letter)) {
        return 0;
    }
    for (size_t i = 0; i < font->face_count; i++) {
        const FT_UInt next = FT_Get_Char_Index(font->faces[i]->face, next_letter);
        if (next != 0U) { /* Glyphs of different files have no kerning. */
            const int64_t distance =
                font->faces[i] == face ? emp_kerning_distance(&face->kerning, face->face, glyph, next) : 0;
            return distance * font->size * 65536 / face->face->units_per_EM;
        }
    }
    return 0;
}

static uint16_t round_advance(int64_t advance)
{
    const int64_t pixels = advance > 0 ? (advance + 32768) / 65536 : 0;
    return pixels < UINT16_MAX ? (uint16_t)pixels : UINT16_MAX;
}

static bool get_glyph(const lv_font_t *lvgl_font, lv_font_glyph_dsc_t *result, uint32_t letter, uint32_t next_letter)
{
    const text_font_t *font = lvgl_font->dsc;
    if (is_invisible(letter)) {
        result->format = LV_FONT_GLYPH_FORMAT_A8;
        return true; /* All sizes are 0. */
    }
    font_face_t *face = NULL;
    const glyph_t *glyph = find_glyph(font, letter, &face);
    const bool is_missing = glyph == NULL;
    if (is_missing) {
        face = font->inter;
        glyph = emp_glyph_get(face, font->size, REPLACEMENT_GLYPH);
        if (glyph == NULL) {
            return false;
        }
    }
    const int64_t kerning = is_missing ? 0 : find_kerning(font, face, glyph->index, next_letter);
    result->adv_w = round_advance(glyph->advance + kerning);
    result->box_w = (uint16_t)glyph->width;
    result->box_h = (uint16_t)glyph->height;
    result->ofs_x = (int16_t)glyph->left;
    result->ofs_y = (int16_t)(glyph->top - (int32_t)glyph->height);
    result->stride = 0;
    result->format = LV_FONT_GLYPH_FORMAT_A8;
    result->gid.index = ((uint32_t)face->file << 16) | glyph->index;
    result->is_placeholder = is_missing; /* LVGL then also asks the font of lvgl_font->fallback. */
    return true;
}

font_face_t *emp_text_face_of(const lv_font_t *font, uint32_t glyph, uint32_t *index, int32_t *size)
{
    if (font == NULL || font->get_glyph_dsc != get_glyph) {
        return NULL;
    }
    const text_font_t *text_font = font->dsc;
    for (size_t i = 0; i < text_font->face_count; i++) {
        font_face_t *face = text_font->faces[i];
        if (face->file == glyph >> 16 && (glyph & 0xFFFFU) < (uint32_t)face->face->num_glyphs) {
            *index = glyph & 0xFFFFU;
            *size = text_font->size;
            return face;
        }
    }
    return NULL;
}

static bool copy_image(const lv_font_glyph_dsc_t *glyph, uint8_t *pixels, size_t stride, size_t height)
{
    emp_glyph_image_t image = {0};
    if (emp_text_glyph_image(glyph->resolved_font, glyph->gid.index, EMP_GLYPH_GRAYSCALE, &image) != EMP_OK ||
        image.width > stride || image.height > height) {
        return false;
    }
    for (size_t row = 0; row < image.height; row++) {
        (void)memcpy(pixels + row * stride, image.pixels + row * image.stride, image.width);
    }
    return true;
}

#if LVGL_VERSION_MAJOR >= 10
/* The next version of LVGL hides the content of a buffer. The CI job for the newest LVGL code uses this function. */
static const void *get_image(lv_font_glyph_dsc_t *glyph, lv_draw_buf_t *buffer, const lv_draw_buf_interface_t *memory)
{
    (void)memory; /* LVGL made the buffer already. */
    lv_draw_buf_mapping_t mapping;
    if (buffer == NULL || lv_draw_buf_map(buffer, NULL, LV_DRAW_BUF_ACCESS_WRITE, &mapping) != LV_RESULT_OK) {
        return NULL;
    }
    const size_t height = (size_t)lv_area_get_height(&mapping.area);
    const bool copied = copy_image(glyph, mapping.data, mapping.stride, height);
    lv_draw_buf_unmap(&mapping);
    return copied ? buffer : NULL;
}
#else
static const void *get_image(lv_font_glyph_dsc_t *glyph, lv_draw_buf_t *buffer)
{
    return buffer != NULL && copy_image(glyph, buffer->data, buffer->header.stride, buffer->header.h) ? buffer : NULL;
}
#endif

/* --- Fonts --- */

static void add_face(text_font_t *font, size_t file)
{
    for (size_t i = 0; i < font->face_count; i++) {
        if (font->faces[i]->file == file) {
            return;
        }
    }
    font_face_t *face = NULL;
    const emp_result_t result = emp_font_face_get(file, font->weight, &face);
    if (result != EMP_OK) {
        emp_log(EMP_LOG_WARNING, "The font %s with the weight %u is not available: %s.",
                emp_font_files_get(file)->family, (unsigned)font->weight, emp_result_text(result));
        return;
    }
    font->faces[font->face_count] = face;
    font->face_count++;
}

static int32_t scale(const text_font_t *font, int32_t units)
{
    const int64_t units_per_em = font->faces[0]->face->units_per_EM;
    const int64_t pixels_2 = 2 * (int64_t)units * font->size;
    return (int32_t)((pixels_2 + (units >= 0 ? units_per_em : -units_per_em)) / (2 * units_per_em));
}

static int8_t limit_i8(int32_t value)
{
    return (int8_t)LV_CLAMP(INT8_MIN, value, INT8_MAX);
}

static void set_metrics(text_font_t *font)
{
    FT_Face face = font->faces[0]->face;
    const int32_t descent = scale(font, -face->descender);
    const int32_t underline = scale(font, face->underline_thickness);
    font->lvgl.base_line = descent;
    font->lvgl.line_height = scale(font, face->ascender) + descent;
    font->lvgl.underline_thickness = limit_i8(LV_MAX(underline, 1));
    /* FreeType gives the center of the line, and LVGL needs its top. */
    font->lvgl.underline_position = limit_i8(scale(font, face->underline_position + face->underline_thickness / 2));
    const TT_OS2 *os2 = FT_Get_Sfnt_Table(face, FT_SFNT_OS2);
    if (os2 != NULL && os2->version != 0xFFFFU && os2->version >= 2U) {
        font->lvgl.cap_height = scale(font, os2->sCapHeight);
        font->lvgl.x_height = scale(font, os2->sxHeight);
    }
}

/* Selects the files of the font. After an error, the font keeps its old values. Returns EMP_ERROR_LIMIT_REACHED if there are too many
 * faces. */
static emp_result_t select_faces(text_font_t *font)
{
    text_font_t selected = *font;
    selected.face_count = 0;
    size_t file = 0;
    if (!emp_font_files_find(font->family, font->weight, &file)) {
        file = INTER_FILE;
    }
    add_face(&selected, file);
    for (size_t i = 0; i < emp_font_files_count(); i++) {
        const font_file_t *fallback = emp_font_files_get(i);
        if (fallback->fallback && emp_font_files_find(fallback->family, font->weight, &file)) {
            add_face(&selected, file);
        }
    }
    const emp_result_t result = emp_font_face_get(INTER_FILE, font->weight, &selected.inter);
    if (result != EMP_OK) {
        return result;
    }
    add_face(&selected, INTER_FILE);
    set_metrics(&selected);
    *font = selected;
    return EMP_OK;
}

void emp_text_update_fonts(void)
{
    for (size_t i = 0; i < font_count; i++) {
        (void)select_faces(fonts[i]); /* After a failure, the font keeps its old files and still draws text. */
    }
    if (font_count > 0U) {
        lv_obj_report_style_change(NULL);
    }
}

static const text_font_t *find_font(const char *family, uint32_t weight, int32_t size)
{
    for (size_t i = 0; i < font_count; i++) {
        const text_font_t *font = fonts[i];
        if (font->size == size && font->weight == weight && strcmp(font->family, family) == 0) {
            return font;
        }
    }
    return NULL;
}

/* Returns the font that looks most similar. A different family is worse than a different weight, and a different weight
 * is worse than a different size. */
static const text_font_t *find_similar_font(const char *family, uint32_t weight, int32_t size)
{
    const text_font_t *best = NULL;
    uint32_t best_difference = UINT32_MAX;
    for (size_t i = 0; i < font_count; i++) {
        const text_font_t *font = fonts[i];
        const uint32_t weight_difference = font->weight > weight ? font->weight - weight : weight - font->weight;
        const uint32_t size_difference = (uint32_t)(font->size > size ? font->size - size : size - font->size);
        const uint32_t difference = (strcmp(font->family, family) == 0 ? 0U : 1U << 24) + weight_difference * 2048U +
                                    size_difference;
        if (difference < best_difference) {
            best_difference = difference;
            best = font;
        }
    }
    return best;
}

static void warn_unknown_family(const char *family)
{
    size_t file = 0;
    if (emp_font_files_find(family, 400, &file)) {
        return;
    }
    for (size_t i = 0; i < font_count; i++) {
        if (strcmp(fonts[i]->family, family) == 0) {
            return; /* The log has the message already. */
        }
    }
    emp_log(EMP_LOG_WARNING, "No font has the family name %s. The text uses Inter.", family);
}

static emp_result_t add_font(const char *family, uint32_t weight, int32_t size)
{
    text_font_t *font = emp_alloc_zeroed(1, sizeof(*font));
    if (font == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    (void)memcpy(font->family, family, strlen(family) + 1U); /* emp_text_font examined the length. */
    font->weight = weight;
    font->size = size;
    font->lvgl.dsc = font;
    font->lvgl.get_glyph_dsc = get_glyph;
    font->lvgl.get_glyph_bitmap = get_image;
    font->lvgl.fallback = lv_font_get_default(); /* It has the symbols of LVGL, for example the arrow of a dropdown. */
    const emp_result_t result = select_faces(font);
    if (result != EMP_OK) {
        emp_free(font);
        return result;
    }
    warn_unknown_family(family);
    fonts[font_count] = font;
    font_count++;
    return EMP_OK;
}

static void report_limit(void)
{
    if (!limit_reported) {
        emp_log(EMP_LOG_WARNING,
                "The app uses more than %d fonts, or more than %d weights of font files. New text gets a similar font.",
                FONTS_MAX, FONT_FACES_MAX);
        limit_reported = true;
    }
}

emp_result_t emp_text_font(const char *family, uint32_t weight, int32_t size, const lv_font_t **font)
{
    *font = NULL;
    if (family == NULL || memchr(family, '\0', EMP_FONT_FAMILY_MAX) == NULL || weight < WEIGHT_MIN ||
        weight > WEIGHT_MAX || size < 1 || size > FONT_SIZE_MAX) {
        emp_log(EMP_LOG_ERROR, "A font needs a family name, a weight from %d to %d and a size from 1 to %d pixels.",
                WEIGHT_MIN, WEIGHT_MAX, FONT_SIZE_MAX);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    const text_font_t *found = find_font(family, weight, size);
    emp_result_t result = EMP_OK;
    if (found == NULL) {
        result = font_count < FONTS_MAX ? add_font(family, weight, size) : EMP_ERROR_LIMIT_REACHED;
        found = result == EMP_OK ? fonts[font_count - 1U] : NULL;
    }
    if (result == EMP_ERROR_LIMIT_REACHED) {
        report_limit();
        found = find_similar_font(family, weight, size);
    }
    if (found == NULL) {
        return result;
    }
    *font = &found->lvgl;
    return EMP_OK;
}

/* --- The place for a shaping library --- */

/* Reads one character as LVGL does: wrong bytes give the character 0, which is not visible. */
static uint32_t read_letter(const char *text, size_t length, size_t *offset)
{
    const uint8_t first = (uint8_t)text[*offset];
    (*offset)++;
    if (first < 0x80U) {
        return first;
    }
    size_t rest = 0;
    uint32_t letter = 0;
    if ((first & 0xE0U) == 0xC0U) {
        rest = 1;
        letter = first & 0x1FU;
    } else if ((first & 0xF0U) == 0xE0U) {
        rest = 2;
        letter = first & 0x0FU;
    } else if ((first & 0xF8U) == 0xF0U) {
        rest = 3;
        letter = first & 0x07U;
    }
    for (size_t i = 0; i < rest; i++) {
        if (*offset == length || ((uint8_t)text[*offset] & 0xC0U) != 0x80U) {
            return 0;
        }
        letter = (letter << 6) | ((uint8_t)text[*offset] & 0x3FU);
        (*offset)++;
    }
    return letter;
}

emp_result_t emp_text_shape(const lv_font_t *font, const char *text, size_t length, emp_placed_glyph_t *glyphs,
                            size_t capacity, size_t *count)
{
    *count = 0;
    if (font == NULL || (text == NULL && length > 0U) || (glyphs == NULL && capacity > 0U) || length > UINT32_MAX) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    int64_t x = 0;
    size_t offset = 0;
    while (offset < length) {
        const size_t start = offset;
        const uint32_t letter = read_letter(text, length, &offset);
        size_t next_offset = offset;
        const uint32_t next_letter = offset < length ? read_letter(text, length, &next_offset) : 0U;
        lv_font_glyph_dsc_t glyph;
        const bool found = lv_font_get_glyph_dsc(font, &glyph, letter, next_letter);
        if (*count < capacity) {
            glyphs[*count] = (emp_placed_glyph_t){
                .font = found ? glyph.resolved_font : NULL,
                .glyph = glyph.gid.index,
                .text_offset = (uint32_t)start,
                .x = (float)x,
                .y = 0.0f,
            };
        }
        (*count)++;
        x += is_invisible(letter) ? 0 : glyph.adv_w;
    }
    return *count <= capacity ? EMP_OK : EMP_ERROR_LIMIT_REACHED;
}
