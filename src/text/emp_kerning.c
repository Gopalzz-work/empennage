/* Kerning: some pairs of glyphs, for example "AV", need a smaller distance. The values are in the table GPOS of a font.
 *
 * FreeType can read only GPOS tables with constant values. In a variable font such as Inter, the values change with the
 * weight, thus this file reads the table itself. It supports pair adjustment (lookup type 2) of the feature "kern".
 * The names in this file are those of the OpenType specification. */

#include "font_private.h"

#include <freetype/ftmm.h>

#include <math.h>

enum {
    FEATURES_MAX = 1024,       /* These limits stop a damaged table that has endless lists. */
    FEATURE_LOOKUPS_MAX = 256,
    SUBTABLES_MAX = 1024,
    LOOKUP_PAIR = 2,
    LOOKUP_EXTENSION = 9,
    VALUE_X_ADVANCE = 0x04,
    VALUE_X_ADVANCE_DEVICE = 0x40,
    DEVICE_IS_VARIATION = 0x8000,
    VARIATION_LONG_WORDS = 0x8000
};

static int32_t read_i16(bytes_t bytes, size_t offset)
{
    const int32_t value = emp_read_u16(bytes, offset);
    return value >= 0x8000 ? value - 0x10000 : value;
}

static int32_t read_i8(bytes_t bytes, size_t offset)
{
    const int32_t value = offset < bytes.size ? bytes.data[offset] : 0;
    return value >= 0x80 ? value - 0x100 : value;
}

static bytes_t follow_u16(bytes_t bytes, size_t offset)
{
    return emp_bytes_from(bytes, emp_read_u16(bytes, offset));
}

/* --- Values that change with the weight (ItemVariationStore) --- */

static float read_f2dot14(bytes_t bytes, size_t offset)
{
    return (float)read_i16(bytes, offset) / 16384.0f;
}

/* Returns how much a region applies at the position of the face, from 0 to 1. */
static float calculate_region(const kerning_t *kerning, bytes_t regions, size_t region)
{
    const size_t axis_count = emp_read_u16(regions, 0);
    if (axis_count > FONT_AXES_MAX || region >= emp_read_u16(regions, 2)) {
        return 0.0f;
    }
    float factor = 1.0f;
    for (size_t i = 0; i < axis_count; i++) {
        const size_t axis = 4U + (region * axis_count + i) * 6U;
        const float start = read_f2dot14(regions, axis);
        const float peak = read_f2dot14(regions, axis + 2U);
        const float end = read_f2dot14(regions, axis + 4U);
        const float position = kerning->axes[i];
        const bool ignored = peak == 0.0f || start > peak || peak > end || (start < 0.0f && end > 0.0f);
        if (ignored || position == peak) {
            continue;
        }
        if (position <= start || position >= end) {
            return 0.0f;
        }
        factor *= position < peak ? (position - start) / (peak - start) : (end - position) / (end - peak);
    }
    return factor;
}

/* Returns the change of one value. outer and inner are its place in the store. */
static float calculate_variation(const kerning_t *kerning, size_t outer, size_t inner)
{
    const bytes_t store = kerning->variations;
    if (outer >= emp_read_u16(store, 6)) {
        return 0.0f;
    }
    const bytes_t regions = emp_bytes_from(store, emp_read_u32(store, 2));
    const bytes_t data = emp_bytes_from(store, emp_read_u32(store, 8U + outer * 4U));
    const uint16_t word_field = emp_read_u16(data, 2);
    const size_t region_count = emp_read_u16(data, 4);
    const size_t word_count = word_field & 0x7FFFU;
    if ((word_field & VARIATION_LONG_WORDS) != 0U || word_count > region_count || inner >= emp_read_u16(data, 0)) {
        return 0.0f; /* Kerning never needs 32-bit numbers. */
    }
    const size_t row = 6U + region_count * 2U + inner * (region_count + word_count);
    float sum = 0.0f;
    for (size_t i = 0; i < region_count; i++) {
        const int32_t delta =
            i < word_count ? read_i16(data, row + i * 2U) : read_i8(data, row + word_count + i);
        if (delta != 0) {
            sum += (float)delta * calculate_region(kerning, regions, emp_read_u16(data, 6U + i * 2U));
        }
    }
    return sum;
}

/* --- Pairs --- */

static size_t count_bits(uint32_t value)
{
    size_t count = 0;
    for (uint32_t bit = 0x80; bit != 0U; bit >>= 1) {
        count += (value & bit) != 0U ? 1U : 0U;
    }
    return count;
}

/* Reads the horizontal advance of a ValueRecord. parent is the table that contains the record. */
static int32_t read_value(const kerning_t *kerning, bytes_t parent, size_t offset, uint32_t format)
{
    if ((format & VALUE_X_ADVANCE) == 0U) {
        return 0;
    }
    float value = (float)read_i16(parent, offset + 2U * count_bits(format & (VALUE_X_ADVANCE - 1U)));
    if ((format & VALUE_X_ADVANCE_DEVICE) != 0U) {
        const size_t field = offset + 2U * count_bits(format & (VALUE_X_ADVANCE_DEVICE - 1U));
        const bytes_t device = follow_u16(parent, field);
        if (emp_read_u16(parent, field) != 0U && emp_read_u16(device, 4) == DEVICE_IS_VARIATION) {
            value += calculate_variation(kerning, emp_read_u16(device, 0), emp_read_u16(device, 2));
        }
    }
    return (int32_t)lroundf(value);
}

/* Finds the range that contains the glyph in a sorted list of ranges {first glyph, last glyph, value}. */
static bool find_range(bytes_t table, size_t list, size_t count, uint32_t glyph, size_t *range)
{
    size_t low = 0;
    size_t high = count;
    while (low < high) {
        const size_t middle = low + (high - low) / 2U;
        const size_t entry = list + middle * 6U;
        if (glyph < emp_read_u16(table, entry)) {
            high = middle;
        } else if (glyph > emp_read_u16(table, entry + 2U)) {
            low = middle + 1U;
        } else {
            *range = entry;
            return true;
        }
    }
    return false;
}

/* Finds a glyph in a sorted list. Each entry has entry_size bytes and starts with a glyph. */
static bool find_glyph(bytes_t table, size_t list, size_t count, size_t entry_size, uint32_t glyph, size_t *index)
{
    size_t low = 0;
    size_t high = count;
    while (low < high) {
        const size_t middle = low + (high - low) / 2U;
        const uint32_t found = emp_read_u16(table, list + middle * entry_size);
        if (found == glyph) {
            *index = middle;
            return true;
        }
        if (glyph < found) {
            high = middle;
        } else {
            low = middle + 1U;
        }
    }
    return false;
}

static bool find_coverage(bytes_t coverage, uint32_t glyph, size_t *index)
{
    const size_t count = emp_read_u16(coverage, 2);
    if (emp_read_u16(coverage, 0) == 1U) {
        return find_glyph(coverage, 4, count, 2, glyph, index);
    }
    size_t range = 0;
    if (!find_range(coverage, 4, count, glyph, &range)) {
        return false;
    }
    *index = emp_read_u16(coverage, range + 4U) + (glyph - emp_read_u16(coverage, range));
    return true;
}

static uint32_t find_class(bytes_t classes, uint32_t glyph)
{
    if (emp_read_u16(classes, 0) == 1U) {
        const uint32_t first = emp_read_u16(classes, 2);
        const uint32_t count = emp_read_u16(classes, 4);
        return glyph >= first && glyph - first < count ? emp_read_u16(classes, 6U + (glyph - first) * 2U) : 0U;
    }
    size_t range = 0;
    return find_range(classes, 4, emp_read_u16(classes, 2), glyph, &range) ? emp_read_u16(classes, range + 4U) : 0U;
}

/* Returns true if the subtable has the pair. No other subtable of the lookup then applies. */
static bool read_pair(const kerning_t *kerning, bytes_t subtable, uint32_t left, uint32_t right, int32_t *distance)
{
    size_t index = 0;
    if (!find_coverage(follow_u16(subtable, 2), left, &index)) {
        return false;
    }
    const uint32_t format = emp_read_u16(subtable, 4);
    const size_t value_size = 2U * (count_bits(format) + count_bits(emp_read_u16(subtable, 6)));
    if (emp_read_u16(subtable, 0) == 1U) { /* a list of pairs */
        if (index >= emp_read_u16(subtable, 8)) {
            return false;
        }
        const bytes_t set = follow_u16(subtable, 10U + index * 2U);
        const size_t entry_size = 2U + value_size;
        size_t pair = 0;
        if (!find_glyph(set, 2, emp_read_u16(set, 0), entry_size, right, &pair)) {
            return false;
        }
        *distance = read_value(kerning, set, 2U + pair * entry_size + 2U, format);
        return true;
    }
    if (emp_read_u16(subtable, 0) != 2U) { /* a matrix of glyph classes */
        return false;
    }
    const size_t left_class = find_class(follow_u16(subtable, 8), left);
    const size_t right_class = find_class(follow_u16(subtable, 10), right);
    const size_t right_count = emp_read_u16(subtable, 14);
    if (left_class < emp_read_u16(subtable, 12) && right_class < right_count) {
        const size_t value = 16U + (left_class * right_count + right_class) * value_size;
        *distance = read_value(kerning, subtable, value, format);
    }
    return true;
}

static int32_t read_lookup(const kerning_t *kerning, bytes_t lookup, uint32_t left, uint32_t right)
{
    const uint32_t type = emp_read_u16(lookup, 0);
    const size_t count = emp_read_u16(lookup, 4);
    int32_t distance = 0;
    for (size_t i = 0; i < count && i < SUBTABLES_MAX; i++) {
        bytes_t subtable = follow_u16(lookup, 6U + i * 2U);
        uint32_t used_type = type;
        if (type == LOOKUP_EXTENSION) {
            used_type = emp_read_u16(subtable, 2);
            subtable = emp_bytes_from(subtable, emp_read_u32(subtable, 4));
        }
        if (used_type == LOOKUP_PAIR && read_pair(kerning, subtable, left, right, &distance)) {
            break;
        }
    }
    return distance;
}

/* --- Interface --- */

static void add_lookup(kerning_t *kerning, uint32_t offset)
{
    for (size_t i = 0; i < kerning->lookup_count; i++) {
        if (kerning->lookups[i] == offset) {
            return; /* Several scripts share a lookup. */
        }
    }
    if (kerning->lookup_count < KERNING_LOOKUPS_MAX) {
        kerning->lookups[kerning->lookup_count] = offset;
        kerning->lookup_count++;
    }
}

/* Finds the lookups of all features with the name "kern". */
static void find_lookups(kerning_t *kerning)
{
    const bytes_t features = follow_u16(kerning->positions, 6);
    const uint32_t lookup_list = emp_read_u16(kerning->positions, 8);
    const bytes_t lookups = emp_bytes_from(kerning->positions, lookup_list);
    const size_t feature_count = emp_read_u16(features, 0);
    for (size_t i = 0; i < feature_count && i < FEATURES_MAX; i++) {
        const size_t entry = 2U + i * 6U;
        if (emp_read_u32(features, entry) != 0x6B65726EU) { /* kern */
            continue;
        }
        const bytes_t feature = follow_u16(features, entry + 4U);
        const size_t count = emp_read_u16(feature, 2);
        for (size_t j = 0; j < count && j < FEATURE_LOOKUPS_MAX; j++) {
            const size_t lookup = emp_read_u16(feature, 4U + j * 2U);
            if (lookup < emp_read_u16(lookups, 0)) {
                add_lookup(kerning, lookup_list + emp_read_u16(lookups, 2U + lookup * 2U));
            }
        }
    }
}

void emp_kerning_init(kerning_t *kerning, bytes_t file, FT_Face face)
{
    *kerning = (kerning_t){.positions = emp_font_file_table(file, "GPOS")};
    find_lookups(kerning);
    const bytes_t definitions = emp_font_file_table(file, "GDEF");
    if (emp_read_u16(definitions, 2) >= 3U && emp_read_u32(definitions, 14) != 0U) {
        kerning->variations = emp_bytes_from(definitions, emp_read_u32(definitions, 14));
    }
    FT_Fixed axes[FONT_AXES_MAX] = {0};
    if (FT_HAS_MULTIPLE_MASTERS(face) && FT_Get_Var_Blend_Coordinates(face, FONT_AXES_MAX, axes) == FT_Err_Ok) {
        for (size_t i = 0; i < FONT_AXES_MAX; i++) {
            kerning->axes[i] = (float)axes[i] / 65536.0f;
        }
    }
}

int32_t emp_kerning_distance(kerning_t *kerning, FT_Face face, uint32_t left, uint32_t right)
{
    const uint32_t glyphs = (left << 16) | (right & 0xFFFFU);
    kerning_pair_t *pair = &kerning->cache[((glyphs * 2654435761U) >> 16) % KERNING_CACHE_SIZE];
    if (glyphs == 0U || pair->glyphs == glyphs) {
        return pair->distance;
    }
    int32_t distance = 0;
    for (size_t i = 0; i < kerning->lookup_count; i++) {
        distance += read_lookup(kerning, emp_bytes_from(kerning->positions, kerning->lookups[i]), left, right);
    }
    FT_Vector old_table = {0}; /* An old font has the table kern in place of GPOS. FreeType reads it. */
    if (kerning->lookup_count == 0U && FT_HAS_KERNING(face) &&
        FT_Get_Kerning(face, left, right, FT_KERNING_UNSCALED, &old_table) == FT_Err_Ok) {
        distance = (int32_t)old_table.x;
    }
    *pair = (kerning_pair_t){.glyphs = glyphs, .distance = distance};
    return distance;
}
