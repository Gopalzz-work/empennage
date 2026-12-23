/* Textures: write, read back, and the order of the work of the GPU. */

#include "shaders/generated/texture_frag.h"
#include "shaders/generated/texture_vert.h"

#include <emp_internal/gpu.h>
#include <empennage/testkit.h>
#include <stdlib.h>
#include <string.h>

enum { SIZE = 8 }; /* the width and the height of the target */

static emp_gpu_target_t *target;
static emp_gpu_pipeline_t *pipeline;
static PFN_vkCmdDraw draw_command;

static VkRect2D make_area(int32_t x, int32_t y, uint32_t width, uint32_t height)
{
    return (VkRect2D){.offset = {x, y}, .extent = {width, height}};
}

static emp_gpu_texture_t *make_texture(uint32_t width, uint32_t height, VkFormat format)
{
    const emp_gpu_texture_desc_t desc = {.width = width, .height = height, .format = format, .render_target = true};
    emp_gpu_texture_t *texture = NULL;
    emp_check(emp_gpu_texture_create(&desc, &texture) == EMP_OK, "the texture exists");
    return texture;
}

static bool fill(emp_gpu_texture_t *texture, uint32_t width, uint32_t height, uint32_t color)
{
    uint32_t *pixels = malloc((size_t)width * height * sizeof(*pixels));
    if (pixels == NULL) {
        return false;
    }
    for (size_t i = 0; i < (size_t)width * height; i++) {
        pixels[i] = color;
    }
    const emp_result_t result =
        emp_gpu_texture_write(texture, make_area(0, 0, width, height), pixels, width * sizeof(*pixels));
    free(pixels); /* The function copied the pixels. */
    return result == EMP_OK;
}

static bool has_color(const uint32_t *pixels, VkRect2D area, uint32_t color)
{
    for (uint32_t i = 0; i < area.extent.width * area.extent.height; i++) {
        const uint32_t x = (uint32_t)area.offset.x + i % area.extent.width;
        const uint32_t y = (uint32_t)area.offset.y + i / area.extent.width;
        if (pixels[y * SIZE + x] != color) {
            return false;
        }
    }
    return true;
}

static void begin_frame(emp_gpu_frame_t *frame)
{
    emp_check(emp_gpu_frame_begin(target, SIZE, SIZE, frame) == EMP_OK, "the frame starts");
}

static void end_frame(emp_gpu_frame_t *frame)
{
    emp_check(emp_gpu_frame_end(frame, NULL, 0) == EMP_OK, "the frame ends");
}

static void read_target(uint32_t *pixels)
{
    emp_check(emp_gpu_target_read(target, (uint8_t *)pixels, (size_t)SIZE * SIZE * 4U) == EMP_OK,
              "the test reads the image");
}

/* Draws source into the area of destination, or of the target for NULL. */
static void draw(emp_gpu_frame_t *frame, emp_gpu_texture_t *destination, VkRect2D area, const emp_gpu_texture_t *source,
                 bool nearest)
{
    emp_check(emp_gpu_pass_begin(frame, destination, area, true) == EMP_OK, "the pass starts");
    emp_gpu_bind(frame, pipeline, source);
    const float constant = nearest ? 1.0f : 0.0f;
    emp_gpu_push(frame, &constant, sizeof(constant));
    draw_command(frame->commands, 4, 1, 0, 0);
    emp_gpu_pass_end(frame);
}

/* --- Write and read --- */

static void check_format(VkFormat format, size_t pixel_size)
{
    enum { WIDTH = 37, HEIGHT = 23, PADDING = 5 };
    static unsigned char written[(WIDTH * 4 + PADDING) * HEIGHT];
    static unsigned char pixels[WIDTH * HEIGHT * 4];
    const size_t row_size = WIDTH * pixel_size;
    const size_t stride = row_size + PADDING;
    for (size_t i = 0; i < stride * HEIGHT; i++) {
        written[i] = (unsigned char)(i * 7U % 251U);
    }
    emp_gpu_texture_t *texture = make_texture(WIDTH, HEIGHT, format);
    emp_check(emp_gpu_texture_write(texture, make_area(0, 0, WIDTH, HEIGHT), written, stride) == EMP_OK,
              "the test writes the texture");
    emp_check(emp_gpu_texture_read(texture, pixels, row_size * HEIGHT) == EMP_OK, "the test reads the texture");
    bool is_equal = true;
    for (size_t row = 0; row < HEIGHT; row++) {
        is_equal = is_equal && memcmp(&pixels[row * row_size], &written[row * stride], row_size) == 0;
    }
    emp_check(is_equal, "the pixels are the same");
    emp_check(emp_gpu_texture_read(texture, pixels, row_size * HEIGHT - 1U) == EMP_ERROR_INVALID_ARGUMENT,
              "the size must be correct");
    emp_gpu_texture_destroy(texture);
}

static void check_part(void)
{
    static const uint32_t part[] = {1, 2, 3, 4, 5, 6};
    uint32_t pixels[SIZE * SIZE];
    emp_gpu_texture_t *texture = make_texture(SIZE, SIZE, VK_FORMAT_R8G8B8A8_UNORM);
    emp_check(emp_gpu_texture_read(texture, pixels, sizeof(pixels)) == EMP_ERROR_INVALID_ARGUMENT,
              "a new texture has no content");
    emp_check(emp_gpu_texture_write(texture, make_area(4, 5, 3, 2), part, 12) == EMP_OK, "the test writes a part");
    emp_check(emp_gpu_texture_write(texture, make_area(7, 7, 1, 1), part, 4) == EMP_OK, "the test writes a corner");
    emp_check(emp_gpu_texture_read(texture, pixels, sizeof(pixels)) == EMP_OK, "the test reads the texture");
    uint32_t expected[SIZE * SIZE] = {0};
    for (uint32_t i = 0; i < 6U; i++) {
        expected[(5U + i / 3U) * SIZE + 4U + i % 3U] = i + 1U;
    }
    expected[7U * SIZE + 7U] = 1;
    emp_check(memcmp(pixels, expected, sizeof(pixels)) == 0, "the other pixels are transparent");

    const VkRect2D wrong[] = {make_area(-1, 0, 2, 1), make_area(0, 8, 1, 1), make_area(6, 0, 3, 1),
                              make_area(0, 0, 0, 1), make_area(1, 1, UINT32_MAX, 1)};
    for (size_t i = 0; i < sizeof(wrong) / sizeof(wrong[0]); i++) {
        emp_check(emp_gpu_texture_write(texture, wrong[i], part, 12) == EMP_ERROR_INVALID_ARGUMENT,
                  "an area outside the texture is an error");
    }
    emp_check(emp_gpu_texture_write(texture, make_area(0, 0, 3, 1), part, 11) == EMP_ERROR_INVALID_ARGUMENT,
              "a row must fit into the stride");
    emp_gpu_texture_destroy(texture);
}

static void check_wrong_descriptions(void)
{
    const uint32_t too_large = emp_gpu_device()->texture_size_max + 1U;
    emp_gpu_texture_t *texture = NULL;
    emp_gpu_texture_desc_t desc = {.width = 0, .height = 4, .format = VK_FORMAT_R8_UNORM};
    emp_check(emp_gpu_texture_create(&desc, &texture) == EMP_ERROR_INVALID_ARGUMENT, "a texture has pixels");
    desc.width = too_large;
    emp_check(emp_gpu_texture_create(&desc, &texture) == EMP_ERROR_LIMIT_REACHED, "the size has a limit");
    desc = (emp_gpu_texture_desc_t){.width = 4, .height = 4, .format = VK_FORMAT_D16_UNORM};
    emp_check(emp_gpu_texture_create(&desc, &texture) == EMP_ERROR_NOT_SUPPORTED && texture == NULL,
              "a different format is an error");
    emp_gpu_texture_destroy(NULL);
}

/* --- Textures in a frame --- */

static void check_write_between_passes(void)
{
    const VkRect2D left = make_area(0, 0, 4, 8);
    const VkRect2D right = make_area(4, 0, 4, 8);
    emp_gpu_texture_t *texture = make_texture(4, 4, VK_FORMAT_R8G8B8A8_UNORM);
    emp_check(fill(texture, 4, 4, 0xFF0000FFU), "the texture is red before the frame");
    emp_gpu_frame_t frame;
    begin_frame(&frame);
    draw(&frame, NULL, left, texture, true);
    emp_check(fill(texture, 4, 4, 0xFF00FF00U), "a write is possible between two passes");
    draw(&frame, NULL, right, texture, true);
    end_frame(&frame);
    emp_check(fill(texture, 4, 4, 0xFFFF0000U), "a write is possible after the frame");
    uint32_t pixels[SIZE * SIZE];
    read_target(pixels);
    emp_check(has_color(pixels, left, 0xFF0000FFU), "the first pass shows the old content");
    emp_check(has_color(pixels, right, 0xFF00FF00U), "the second pass shows the new content");
    emp_gpu_texture_destroy(texture);
}

/* If the memory were free too early, the new texture would get it and change the image. */
static void check_destroy_in_frame(void)
{
    enum { LARGE = 512 };
    emp_gpu_texture_t *texture = make_texture(LARGE, LARGE, VK_FORMAT_R8G8B8A8_UNORM);
    emp_check(fill(texture, LARGE, LARGE, 0xFF0000FFU), "the texture is red");
    emp_gpu_frame_t frame;
    begin_frame(&frame);
    draw(&frame, NULL, make_area(0, 0, SIZE, SIZE), texture, true);
    emp_gpu_texture_destroy(texture);
    emp_gpu_texture_t *next = make_texture(LARGE, LARGE, VK_FORMAT_R8G8B8A8_UNORM);
    emp_check(fill(next, LARGE, LARGE, 0xFF00FF00U), "the next texture is green");
    end_frame(&frame);
    emp_gpu_texture_destroy(next);
    uint32_t pixels[SIZE * SIZE];
    read_target(pixels);
    emp_check(has_color(pixels, make_area(0, 0, SIZE, SIZE), 0xFF0000FFU), "the frame shows the destroyed texture");
}

static uint32_t red_of(uint32_t pixel)
{
    return pixel & 0xFFU;
}

/* Two pixels become 8 pixels. */
static void check_filter(void)
{
    static const uint32_t colors[] = {0xFF000000U, 0xFFFFFFFFU};
    emp_gpu_texture_t *texture = make_texture(2, 1, VK_FORMAT_R8G8B8A8_UNORM);
    emp_check(emp_gpu_texture_write(texture, make_area(0, 0, 2, 1), colors, 8) == EMP_OK, "the test writes 2 pixels");
    emp_gpu_frame_t frame;
    begin_frame(&frame);
    draw(&frame, NULL, make_area(0, 0, 8, 4), texture, true);
    draw(&frame, NULL, make_area(0, 4, 8, 4), texture, false);
    end_frame(&frame);
    uint32_t pixels[SIZE * SIZE];
    read_target(pixels);
    emp_check(has_color(pixels, make_area(0, 0, 4, 4), colors[0]) && has_color(pixels, make_area(4, 0, 4, 4), colors[1]),
              "texelFetch gives the nearest pixel");
    const uint32_t *row = &pixels[(size_t)6 * SIZE];
    emp_check(red_of(row[0]) == 0U && red_of(row[7]) == 255U, "outside the texture is the pixel of the edge");
    /* The centers of the pixels 3 and 4 are at 3/8 and 5/8 of the way from black to white. */
    emp_check(abs((int)red_of(row[3]) - 96) <= 2 && abs((int)red_of(row[4]) - 159) <= 2,
              "the filter mixes the two pixels");
    emp_gpu_texture_destroy(texture);
}

static void check_target_and_copy(void)
{
    emp_gpu_texture_t *source = make_texture(4, 4, VK_FORMAT_R8G8B8A8_UNORM);
    emp_gpu_texture_t *layer = make_texture(SIZE, SIZE, VK_FORMAT_R8G8B8A8_UNORM);
    emp_gpu_texture_t *copy = make_texture(4, 4, VK_FORMAT_R8G8B8A8_UNORM);
    emp_gpu_texture_t *backdrop = make_texture(4, 4, VK_FORMAT_R8G8B8A8_UNORM);
    emp_gpu_texture_t *gray = make_texture(4, 4, VK_FORMAT_R8_UNORM);
    emp_check(fill(source, 4, 4, 0xFF0000FFU), "the texture is red");
    emp_gpu_frame_t frame;
    begin_frame(&frame);
    draw(&frame, layer, make_area(0, 0, 4, SIZE), source, true);
    emp_check(emp_gpu_copy(&frame, layer, make_area(2, 1, 4, 4), copy) == EMP_OK, "a frame copies a texture");
    draw(&frame, NULL, make_area(0, 0, SIZE, SIZE), layer, true);
    emp_check(emp_gpu_copy(&frame, NULL, make_area(3, 0, 2, 2), backdrop) == EMP_OK, "a frame copies its image");
    emp_check(emp_gpu_copy(&frame, layer, make_area(0, 0, 4, 4), gray) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_gpu_copy(&frame, layer, make_area(0, 0, 5, 1), copy) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_gpu_copy(&frame, layer, make_area(5, 0, 4, 1), copy) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_gpu_copy(&frame, layer, make_area(0, 0, 4, 4), layer) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_gpu_copy(&frame, gray, make_area(0, 0, 4, 4), copy) == EMP_ERROR_INVALID_ARGUMENT,
              "a copy that is not possible is an error");
    end_frame(&frame);

    uint32_t pixels[SIZE * SIZE];
    read_target(pixels);
    emp_check(has_color(pixels, make_area(0, 0, 4, SIZE), 0xFF0000FFU) &&
                  has_color(pixels, make_area(4, 0, 4, SIZE), 0),
              "the frame shows the texture that a pass changed");
    static const uint32_t row[] = {0xFF0000FFU, 0xFF0000FFU, 0, 0};
    uint32_t part[16];
    emp_check(emp_gpu_texture_read(copy, part, sizeof(part)) == EMP_OK && memcmp(&part[12], row, sizeof(row)) == 0,
              "the copy has the area of the texture");
    static const uint32_t corner[16] = {[0] = 0xFF0000FFU, [4] = 0xFF0000FFU};
    emp_check(emp_gpu_texture_read(backdrop, part, sizeof(part)) == EMP_OK && memcmp(part, corner, sizeof(part)) == 0,
              "the copy has the area of the image, and the other pixels are transparent");
    emp_gpu_texture_destroy(source);
    emp_gpu_texture_destroy(layer);
    emp_gpu_texture_destroy(copy);
    emp_gpu_texture_destroy(backdrop);
    emp_gpu_texture_destroy(gray);
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    draw_command = (PFN_vkCmdDraw)emp_gpu_function("vkCmdDraw");
    emp_check(emp_gpu_target_create(NULL, &target) == EMP_OK, "the target exists");
    const emp_gpu_pipeline_desc_t desc = {
        .vertex = {texture_vert, sizeof(texture_vert)},
        .fragment = {texture_frag, sizeof(texture_frag)},
        .push_constant_size = sizeof(float),
        .target_format = EMP_GPU_TARGET_FORMAT,
    };
    emp_check(emp_gpu_pipeline_create(&desc, &pipeline) == EMP_OK, "the pipeline exists");

    check_format(VK_FORMAT_R8_UNORM, 1);
    check_format(VK_FORMAT_R8G8_UNORM, 2);
    check_format(VK_FORMAT_R8G8B8A8_UNORM, 4);
    check_format(VK_FORMAT_B8G8R8A8_UNORM, 4);
    check_part();
    check_wrong_descriptions();
    check_write_between_passes();
    check_destroy_in_frame();
    check_filter();
    check_target_and_copy();

    emp_gpu_pipeline_destroy(pipeline);
    emp_gpu_target_destroy(target);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
