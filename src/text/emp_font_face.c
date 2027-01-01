/* The font files, and one FreeType face for each file and weight. */

#include "font_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/text.h>

#include <freetype/ftlcdfil.h>
#include <freetype/ftmm.h>
#include <freetype/ftmodapi.h>
#include <freetype/ftoutln.h>
#include <freetype/ftsystem.h>
#include <freetype/tttables.h>

#include <stdlib.h>
#include <string.h>

enum {
    IMAGE_SIDE_MAX = 4 * FONT_SIZE_MAX, /* display pixels. A larger glyph is damage in the font. */
    WEIGHT_NORMAL = 400,
    WEIGHT_MEDIUM = 500
};

static FT_Library library;
static font_file_t files[FONT_FILES_MAX];
static size_t file_count;
static font_face_t *faces[FONT_FACES_MAX];
static size_t face_count;

/* --- Memory of FreeType --- */

static void *allocate(FT_Memory memory, long size)
{
    (void)memory;
    return size > 0 ? emp_alloc((size_t)size) : NULL;
}

static void release(FT_Memory memory, void *block)
{
    (void)memory;
    emp_free(block);
}

static void *reallocate(FT_Memory memory, long old_size, long new_size, void *block)
{
    (void)memory;
    (void)old_size;
    return new_size > 0 ? emp_realloc(block, (size_t)new_size) : NULL;
}

static struct FT_MemoryRec_ memory_functions = {.alloc = allocate, .free = release, .realloc = reallocate};

/* --- Start and stop --- */

emp_result_t emp_font_faces_start(void)
{
    if (FT_New_Library(&memory_functions, &library) != FT_Err_Ok) {
        library = NULL;
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    /* FT_Set_Default_Properties is not used, because the environment of the user must not change the text. */
    FT_Add_Default_Modules(library);
    /* The filter gives a part of each value to the parts beside it, thus a black letter has no color. The FreeType of an app
     * can be built without the filters. It then returns an error, and its other method needs no filter. */
    (void)FT_Library_SetLcdFilter(library, FT_LCD_FILTER_DEFAULT);

    if (emp_inter_font.size == 0U) {
        return EMP_OK; /* The first font of the app replaces Inter. */
    }
    const font_file_t inter = {
        .family = INTER_FAMILY,
        .content = emp_inter_font,
    };
    const emp_result_t result = emp_font_files_add(&inter);
    if (result != EMP_OK) {
        emp_font_faces_stop();
    }
    return result;
}

void emp_font_faces_stop(void)
{
    for (size_t i = 0; i < face_count; i++) {
        (void)FT_Done_Face(faces[i]->face); /* It fails only for a wrong pointer. */
        emp_free(faces[i]);
        faces[i] = NULL;
    }
    face_count = 0;
    if (library != NULL) {
        (void)FT_Done_Library(library);
        library = NULL;
    }
    for (size_t i = 0; i < file_count; i++) {
        emp_free(files[i].owned);
        files[i] = (font_file_t){0};
    }
    file_count = 0;
}

/* --- Files --- */

static uint32_t limit_weight(uint32_t weight, uint32_t min, uint32_t max)
{
    if (weight < min) {
        return min;
    }
    return weight > max ? max : weight;
}

/* Returns the number of the weight axis, or the number of axes if there is no weight axis. */
static FT_UInt find_weight_axis(const FT_MM_Var *variation)
{
    FT_UInt axis = 0;
    while (axis < variation->num_axis && variation->axis[axis].tag != FT_MAKE_TAG('w', 'g', 'h', 't')) {
        axis++;
    }
    return axis;
}

static void read_weights(font_file_t *file, FT_Face face)
{
    const TT_OS2 *os2 = FT_Get_Sfnt_Table(face, FT_SFNT_OS2);
    uint32_t weight = (face->style_flags & FT_STYLE_FLAG_BOLD) != 0 ? 700U : WEIGHT_NORMAL;
    if (os2 != NULL && os2->version != 0xFFFFU && os2->usWeightClass != 0U) {
        weight = limit_weight(os2->usWeightClass, 1, 1000);
    }
    file->weight_min = weight;
    file->weight_max = weight;

    FT_MM_Var *variation = NULL;
    if (!FT_HAS_MULTIPLE_MASTERS(face) || FT_Get_MM_Var(face, &variation) != FT_Err_Ok) {
        return;
    }
    const FT_UInt axis = find_weight_axis(variation);
    if (axis < variation->num_axis && variation->num_axis <= FONT_AXES_MAX) {
        const long min = variation->axis[axis].minimum / 65536;
        const long max = variation->axis[axis].maximum / 65536;
        if (min >= 1 && min <= max && max <= 1000) {
            file->weight_min = (uint32_t)min;
            file->weight_max = (uint32_t)max;
        }
    }
    (void)FT_Done_MM_Var(library, variation);
}

static emp_result_t open_face(const font_file_t *file, FT_Face *face)
{
    const FT_Error error =
        FT_New_Memory_Face(library, file->content.data, (FT_Long)file->content.size, 0, face);
    if (error == FT_Err_Ok) {
        return EMP_OK;
    }
    *face = NULL;
    return error == FT_Err_Out_Of_Memory ? EMP_ERROR_OUT_OF_MEMORY : EMP_ERROR_BAD_FORMAT;
}

/* A font is usable if it has outlines, a table of Unicode characters and one correct glyph as a minimum. */
static bool is_usable(FT_Face face)
{
    if (!FT_IS_SCALABLE(face) || face->units_per_EM == 0U ||
        FT_Select_Charmap(face, FT_ENCODING_UNICODE) != FT_Err_Ok) {
        return false;
    }
    FT_UInt glyph = 0;
    (void)FT_Get_First_Char(face, &glyph);
    return glyph != 0U && FT_Load_Glyph(face, glyph, FT_LOAD_NO_SCALE) == FT_Err_Ok;
}

emp_result_t emp_font_files_add(const font_file_t *file)
{
    if (file_count == (emp_inter_font.size > 0U ? FONT_FILES_MAX : EMP_FONT_FILES_MAX)) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    FT_Face face = NULL;
    const emp_result_t result = open_face(file, &face);
    if (result != EMP_OK) {
        return result;
    }
    font_file_t added = *file;
    const bool usable = is_usable(face);
    if (usable) {
        read_weights(&added, face);
    }
    (void)FT_Done_Face(face);
    if (!usable) {
        return EMP_ERROR_BAD_FORMAT;
    }
    files[file_count] = added;
    file_count++;
    return EMP_OK;
}

size_t emp_font_files_count(void)
{
    return file_count;
}

const font_file_t *emp_font_files_get(size_t index)
{
    return &files[index];
}

/* Returns how bad a file is for a weight. 0 is an exact match. The order is that of CSS: a light weight first looks for
 * lighter files, a bold weight first looks for bolder files, and 400 and 500 replace each other. */
static uint32_t rate_weight(const font_file_t *file, uint32_t weight)
{
    const uint32_t closest = limit_weight(weight, file->weight_min, file->weight_max);
    const uint32_t distance = closest > weight ? closest - weight : weight - closest;
    const bool is_bolder = closest > weight;
    if (distance == 0U) {
        return 0;
    }
    if (weight >= WEIGHT_NORMAL && weight <= WEIGHT_MEDIUM) {
        if (is_bolder) {
            return closest <= WEIGHT_MEDIUM ? distance : 2000U + distance;
        }
        return 1000U + distance;
    }
    return is_bolder == (weight > WEIGHT_MEDIUM) ? distance : 1000U + distance;
}

bool emp_font_files_find(const char *family, uint32_t weight, size_t *index)
{
    uint32_t best = UINT32_MAX;
    for (size_t i = 0; i < file_count; i++) {
        if (strcmp(files[i].family, family) == 0) {
            const uint32_t rating = rate_weight(&files[i], weight);
            if (rating <= best) { /* Of two equal files, the app wants the one that it added last. */
                best = rating;
                *index = i;
            }
        }
    }
    return best != UINT32_MAX;
}

/* --- Faces --- */

static bool set_weight(FT_Face face, uint32_t weight)
{
    FT_MM_Var *variation = NULL;
    if (FT_Get_MM_Var(face, &variation) != FT_Err_Ok) {
        return false;
    }
    FT_Fixed position[FONT_AXES_MAX] = {0};
    const FT_UInt weight_axis = find_weight_axis(variation);
    const FT_UInt axis_count = variation->num_axis;
    const bool possible = axis_count <= FONT_AXES_MAX && weight_axis < axis_count;
    for (FT_UInt i = 0; possible && i < axis_count; i++) {
        position[i] = i == weight_axis ? (FT_Fixed)weight * 65536 : variation->axis[i].def;
    }
    (void)FT_Done_MM_Var(library, variation);
    return possible && FT_Set_Var_Design_Coordinates(face, axis_count, position) == FT_Err_Ok;
}

static emp_result_t prepare_face(font_face_t *face)
{
    const font_file_t *file = &files[face->file];
    const emp_result_t result = open_face(file, &face->face);
    if (result != EMP_OK) {
        return result;
    }
    if (FT_Select_Charmap(face->face, FT_ENCODING_UNICODE) != FT_Err_Ok ||
        (file->weight_min != file->weight_max && !set_weight(face->face, face->weight))) {
        (void)FT_Done_Face(face->face);
        return EMP_ERROR_BAD_FORMAT;
    }
    emp_kerning_init(&face->kerning, file->content, face->face);
    return EMP_OK;
}

emp_result_t emp_font_face_get(size_t file, uint32_t weight, font_face_t **face)
{
    const uint32_t used_weight = limit_weight(weight, files[file].weight_min, files[file].weight_max);
    for (size_t i = 0; i < face_count; i++) {
        if (faces[i]->file == file && faces[i]->weight == used_weight) {
            *face = faces[i];
            return EMP_OK;
        }
    }
    if (face_count == FONT_FACES_MAX) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    font_face_t *added = emp_alloc_zeroed(1, sizeof(*added));
    if (added == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    added->file = file;
    added->weight = used_weight;
    const emp_result_t result = prepare_face(added);
    if (result != EMP_OK) {
        emp_free(added);
        return result;
    }
    faces[face_count] = added;
    face_count++;
    *face = added;
    return EMP_OK;
}

font_face_t *emp_font_face_find_similar(size_t file, uint32_t weight)
{
    font_face_t *best = NULL;
    uint32_t best_difference = UINT32_MAX;
    for (size_t i = 0; i < face_count; i++) {
        const uint32_t difference =
            faces[i]->weight > weight ? faces[i]->weight - weight : weight - faces[i]->weight;
        if (faces[i]->file == file && difference < best_difference) {
            best_difference = difference;
            best = faces[i];
        }
    }
    return best;
}

size_t emp_text_face_count(void)
{
    return face_count;
}

bool emp_font_face_load(font_face_t *face, int32_t size, uint32_t glyph)
{
    if (face->size != size) {
        face->size = 0;
        if (FT_Set_Pixel_Sizes(face->face, 0, (FT_UInt)size) != FT_Err_Ok) {
            return false;
        }
        face->size = size;
    }
    /* The light mode of the auto-hinter moves horizontal edges to full pixels, which makes small text sharp. It does
     * not change the width of a glyph. It also does not run the program code that a font file can contain. */
    if (FT_Load_Glyph(face->face, glyph, FT_LOAD_TARGET_LIGHT | FT_LOAD_NO_BITMAP) != FT_Err_Ok ||
        face->face->glyph->format != FT_GLYPH_FORMAT_OUTLINE) {
        return false;
    }
    FT_BBox box = {0};
    FT_Outline_Get_CBox(&face->face->glyph->outline, &box);
    const FT_Pos limit = (FT_Pos)IMAGE_SIDE_MAX * 64;
    return box.xMin >= -limit && box.xMax <= limit && box.yMin >= -limit && box.yMax <= limit;
}
