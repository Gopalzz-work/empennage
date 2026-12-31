/* The parts of the text module.
 *
 * emp_font_file.c  reads a font file and finds damage
 * emp_font_face.c  the font files, and one FreeType face for each file and weight
 * emp_kerning.c    the distance between two glyphs
 * emp_glyph.c      makes the glyph images and keeps them in a cache
 * emp_text.c       the LVGL fonts
 * emp_font.c       the public interface
 * emp_no_font.c    replaces the Inter font if the CMake option EMP_FONT is none */

#ifndef EMP_FONT_PRIVATE_H
#define EMP_FONT_PRIVATE_H

#include <empennage/core.h>
#include <empennage/font.h>
#include <empennage/limits.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <ft2build.h>
#include <freetype/freetype.h>

enum {
    FONT_FILES_MAX = EMP_FONT_FILES_MAX + 1, /* the fonts of the app and Inter */
    BASE_FILE = 0, /* Inter, or the first font of the app if the library has no font. All fonts use it as their last file. */
    FONT_FACES_MAX = 256,
    FONT_AXES_MAX = 16,
    FONT_SIZE_MAX = 1024,        /* display pixels: the text size 9xl at a display scale of 8 */
    WEIGHT_MIN = 100,
    WEIGHT_MAX = 900,
    KERNING_LOOKUPS_MAX = 32,
    KERNING_CACHE_SIZE = 1024    /* a power of 2 */
};

/* --- Bytes of a font file. A read after the end returns 0, thus a damaged file cannot cause a bad access. --- */

typedef struct bytes {
    const uint8_t *data;
    size_t size;
} bytes_t;

#define INTER_FAMILY "Inter" /* The default theme has this name in each build. */

/* The font in the library, from embed_font.cmake. The size is 0 if the CMake option EMP_FONT is none. A test can supply a different
 * font: the linker uses the one of the test and not the one of the library. */
extern const bytes_t emp_inter_font;

uint16_t emp_read_u16(bytes_t bytes, size_t offset);
uint32_t emp_read_u32(bytes_t bytes, size_t offset);

/* Returns the bytes from offset to the end. */
bytes_t emp_bytes_from(bytes_t bytes, size_t offset);

/* Reads a file into memory. The caller releases the data with emp_free. */
emp_result_t emp_font_file_read(const char *path, uint8_t **data, size_t *size);

/* Returns EMP_ERROR_BAD_FORMAT if the content is not a TrueType or OpenType font, or if it is damaged. It compares the
 * checksum of each table, because FreeType accepts a font with damaged outlines. */
emp_result_t emp_font_file_check(bytes_t file, const char *name);

/* Returns a table of the first font in the file, or no bytes. */
bytes_t emp_font_file_table(bytes_t file, const char *tag);

/* --- Kerning --- */

typedef struct kerning_pair {
    uint32_t glyphs; /* the left glyph in the upper 16 bits. 0: this place is free. */
    int32_t distance;
} kerning_pair_t;

typedef struct kerning {
    bytes_t positions;  /* the table GPOS */
    bytes_t variations; /* how a value changes with the weight */
    uint32_t lookups[KERNING_LOOKUPS_MAX]; /* offsets in GPOS */
    size_t lookup_count;
    float axes[FONT_AXES_MAX]; /* the position on each axis, from -1 to 1 */
    kerning_pair_t cache[KERNING_CACHE_SIZE];
} kerning_t;

/* Finds the kerning of a face. */
void emp_kerning_init(kerning_t *kerning, bytes_t file, FT_Face face);

/* Returns the change of the distance between two glyphs, in font units. */
int32_t emp_kerning_distance(kerning_t *kerning, FT_Face face, uint32_t left, uint32_t right);

/* --- Files and faces --- */

typedef struct font_file {
    char family[EMP_FONT_FAMILY_MAX];
    bytes_t content;
    uint8_t *owned; /* The content, if emp_font_add read it from a file. */
    bool fallback;
    uint32_t weight_min; /* A file without a weight axis has one weight. */
    uint32_t weight_max;
} font_file_t;

/* One file at one weight. Each size uses the same face. */
typedef struct font_face {
    size_t file;
    uint32_t weight;
    FT_Face face;
    int32_t size; /* the active size */
    kerning_t kerning;
} font_face_t;

emp_result_t emp_font_faces_start(void);
void emp_font_faces_stop(void);

/* Adds a file. After an error, the caller keeps owned. */
emp_result_t emp_font_files_add(const font_file_t *file);

size_t emp_font_files_count(void);
const font_file_t *emp_font_files_get(size_t index);

/* Returns the file of the family with the closest weight, or false for an unknown family. */
bool emp_font_files_find(const char *family, uint32_t weight, size_t *index);

/* Returns the face of a file for a weight. The pointer is valid until emp_font_faces_stop. */
emp_result_t emp_font_face_get(size_t file, uint32_t weight, font_face_t **face);

/* Returns the open face of a file with the closest weight, or NULL if the file has no open face. */
font_face_t *emp_font_face_find_similar(size_t file, uint32_t weight);

/* Loads the outline of a glyph into the glyph slot of the face. */
bool emp_font_face_load(font_face_t *face, int32_t size, uint32_t glyph);

/* --- Glyph images --- */

typedef struct glyph glyph_t;

struct glyph {
    glyph_t *next_in_bucket;
    glyph_t *newer;
    glyph_t *older;
    const font_face_t *face;
    int32_t size;
    uint32_t index;
    bool usable;     /* false: the font has the glyph, but FreeType cannot draw it. */
    int32_t advance; /* display pixels * 65536, without kerning */
    int32_t left;
    int32_t top;
    uint32_t width;
    uint32_t height;
    uint8_t *pixels; /* width * height bytes: the coverage of each pixel. They are in the same memory block. */
};

/* Returns the glyph with its grayscale image, or NULL if there is no memory. The pointer is valid until the next
 * call. */
const glyph_t *emp_glyph_get(font_face_t *face, int32_t size, uint32_t index);

/* Releases all images. */
void emp_glyphs_stop(void);

/* --- LVGL fonts --- */

/* Returns the face and the size that a glyph number of the font uses. Returns NULL for a font of a different kind. */
font_face_t *emp_text_face_of(const lv_font_t *font, uint32_t glyph, uint32_t *index, int32_t *size);

/* Gives the existing fonts the files that the app added later, and tells LVGL to measure its text again. */
void emp_text_update_fonts(void);

#endif
