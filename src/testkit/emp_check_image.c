/* Golden images. docs/testing.md describes the folders, the tolerance and the update. */

#include "test_app_private.h"

#include <emp_internal/memory.h>
#include <emp_internal/platform.h>
#include <emp_internal/png_file.h>
#include <empennage/testkit.h>

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    TOLERANCE = 2, /* The largest accepted difference of a color channel, from 0 to 255 */
    PATH_MAX_LENGTH = 1024
};

typedef struct image {
    uint8_t *pixels; /* red, green, blue and alpha, without padding between the rows */
    int32_t width;
    int32_t height;
} image_t;

typedef struct paths {
    char golden[PATH_MAX_LENGTH];
    char actual[PATH_MAX_LENGTH];
    char expected[PATH_MAX_LENGTH];
    char difference[PATH_MAX_LENGTH];
} paths_t;

/* --- Files --- */

static const char *environment(const char *name, const char *default_value)
{
    const char *value = getenv(name);
    return value != NULL && value[0] != '\0' ? value : default_value;
}

/* The name is a part of a path, thus it cannot contain a folder. */
static bool is_valid_name(const char *name)
{
    static const char permitted[] = "abcdefghijklmnopqrstuvwxyz0123456789_";
    return name != NULL && name[0] != '\0' && strspn(name, permitted) == strlen(name);
}

static bool write_path(char *path, const char *folder, const char *renderer, const char *name, const char *ending)
{
    const int length = snprintf(path, PATH_MAX_LENGTH, "%s/%s/%s%s.png", folder, renderer, name, ending);
    return length > 0 && length < PATH_MAX_LENGTH;
}

static bool find_paths(paths_t *paths, const char *renderer, const char *name)
{
    const char *golden = environment("EMP_TEST_GOLDEN_DIR", "golden");
    const char *output = environment("EMP_TEST_OUTPUT_DIR", "test-images");
    return write_path(paths->golden, golden, renderer, name, "") &&
           write_path(paths->actual, output, renderer, name, ".actual") &&
           write_path(paths->expected, output, renderer, name, ".expected") &&
           write_path(paths->difference, output, renderer, name, ".difference");
}

/* Saves an image for a person. The check failed already, thus a second error has no effect. */
static void save(const char *path, const image_t *image)
{
    (void)emp_png_write(path, image->pixels, image->width, image->height);
}

/* --- Images --- */

/* Draws the changes and copies the last frame. */
static bool capture(image_t *image)
{
    lv_display_t *display = emp_test_display();
    if (display == NULL || emp_test_run(0) != EMP_OK) {
        return false;
    }
    image->width = lv_display_get_horizontal_resolution(display);
    image->height = lv_display_get_vertical_resolution(display);
    const size_t size = (size_t)image->width * (size_t)image->height * 4U;
    image->pixels = emp_alloc(size);
    return image->pixels != NULL &&
           emp_platform_renderer()->read_frame(display, image->pixels, size) == EMP_OK;
}

/* Returns the largest difference of the four channels. A pixel outside one of the images has the largest value. */
static int pixel_difference(const image_t *a, const image_t *b, int32_t x, int32_t y)
{
    if (x >= a->width || y >= a->height || x >= b->width || y >= b->height) {
        return 255;
    }
    const uint8_t *pixel_a = a->pixels + ((size_t)y * (size_t)a->width + (size_t)x) * 4U;
    const uint8_t *pixel_b = b->pixels + ((size_t)y * (size_t)b->width + (size_t)x) * 4U;
    int largest = 0;
    for (int channel = 0; channel < 4; channel++) {
        const int difference = abs((int)pixel_a[channel] - (int)pixel_b[channel]);
        largest = difference > largest ? difference : largest;
    }
    return largest;
}

/* The difference image shows a changed pixel in red and an equal pixel in dark gray. */
static void draw_difference(uint8_t *target, const image_t *actual, int32_t x, int32_t y, bool is_different)
{
    uint8_t gray = 0;
    if (x < actual->width && y < actual->height) {
        const uint8_t *pixel = actual->pixels + ((size_t)y * (size_t)actual->width + (size_t)x) * 4U;
        gray = (uint8_t)((pixel[0] + pixel[1] + pixel[2]) / 12);
    }
    target[0] = is_different ? 255 : gray;
    target[1] = is_different ? 0 : gray;
    target[2] = is_different ? 0 : gray;
    target[3] = 255;
}

typedef struct comparison {
    size_t different_pixels;
    int largest_difference;
    int32_t first_x;
    int32_t first_y;
} comparison_t;

/* Compares all pixels. difference is NULL or an image with the larger width and height of the two images. */
static comparison_t compare(const image_t *actual, const image_t *expected, image_t *difference)
{
    comparison_t result = {0};
    const int32_t width = LV_MAX(actual->width, expected->width);
    const int32_t height = LV_MAX(actual->height, expected->height);
    for (int32_t y = 0; y < height; y++) {
        for (int32_t x = 0; x < width; x++) {
            const int value = pixel_difference(actual, expected, x, y);
            if (value > TOLERANCE) {
                if (result.different_pixels == 0U) {
                    result.first_x = x;
                    result.first_y = y;
                }
                result.different_pixels++;
            }
            result.largest_difference = LV_MAX(result.largest_difference, value);
            if (difference != NULL) {
                uint8_t *target = difference->pixels + ((size_t)y * (size_t)width + (size_t)x) * 4U;
                draw_difference(target, actual, x, y, value > TOLERANCE);
            }
        }
    }
    return result;
}

static void save_difference(const char *path, const image_t *actual, const image_t *expected)
{
    image_t difference = {
        .width = LV_MAX(actual->width, expected->width),
        .height = LV_MAX(actual->height, expected->height),
    };
    difference.pixels = emp_alloc((size_t)difference.width * (size_t)difference.height * 4U);
    if (difference.pixels != NULL) {
        (void)compare(actual, expected, &difference);
        save(path, &difference);
        emp_free(difference.pixels);
    }
}

/* --- Check --- */

static void fail_missing(const paths_t *paths, const image_t *actual)
{
    save(paths->actual, actual);
    char message[PATH_MAX_LENGTH * 3];
    (void)snprintf(message, sizeof(message),
                   "The golden image %s is missing or damaged. The actual image is %s. See docs/testing-apps.md.",
                   paths->golden, paths->actual);
    emp_check(false, message);
}

static void fail_different(const paths_t *paths, const image_t *actual, const image_t *expected,
                           const comparison_t *comparison)
{
    save(paths->actual, actual);
    save(paths->expected, expected);
    save_difference(paths->difference, actual, expected);
    char message[PATH_MAX_LENGTH * 3];
    (void)snprintf(message, sizeof(message),
                   "The image (%d x %d) is different from %s (%d x %d): %zu pixels, first at x %d y %d, largest "
                   "difference %d of 255. See %s.",
                   (int)actual->width, (int)actual->height, paths->golden, (int)expected->width,
                   (int)expected->height, comparison->different_pixels, (int)comparison->first_x,
                   (int)comparison->first_y, comparison->largest_difference, paths->difference);
    emp_check(false, message);
}

static void update_golden(const paths_t *paths, const image_t *actual)
{
    const bool written = emp_png_write(paths->golden, actual->pixels, actual->width, actual->height) == EMP_OK;
    if (written) {
        (void)fprintf(stderr, "UPDATED: %s\n", paths->golden);
    }
    emp_check(written, "the testkit writes the golden image");
}

static void check_frame(const paths_t *paths, const image_t *actual)
{
    image_t expected = {0};
    const bool has_golden = emp_png_read(paths->golden, &expected.pixels, &expected.width, &expected.height) == EMP_OK;
    const comparison_t comparison = has_golden ? compare(actual, &expected, NULL) : (comparison_t){0};
    if (has_golden && comparison.different_pixels == 0U) {
        emp_check(true, "the image is equal to the golden image");
    } else if (strcmp(environment("EMP_TEST_UPDATE_IMAGES", "0"), "0") != 0) {
        update_golden(paths, actual);
    } else if (!has_golden) {
        fail_missing(paths, actual);
    } else {
        fail_different(paths, actual, &expected, &comparison);
    }
    emp_free(expected.pixels);
}

void emp_check_image(const char *name)
{
    if (!is_valid_name(name)) {
        emp_check(false, "The name of a golden image can contain only a-z, 0-9 and _.");
        return;
    }
    emp_renderer_info_t info;
    if (emp_renderer_info(&info) != EMP_OK) {
        emp_check(false, "emp_check_image needs emp_test_start.");
        return;
    }
    paths_t paths;
    if (!find_paths(&paths, info.renderer == EMP_RENDERER_VULKAN ? "vulkan" : "software", name)) {
        emp_check(false, "The path of the golden image is too long.");
        return;
    }
    /* An old image of an earlier run would confuse the reader. The files usually do not exist. */
    (void)remove(paths.actual);
    (void)remove(paths.expected);
    (void)remove(paths.difference);

    image_t actual = {0};
    if (capture(&actual)) {
        check_frame(&paths, &actual);
    } else {
        emp_check(false, "The renderer returns no image.");
    }
    emp_free(actual.pixels);
}
