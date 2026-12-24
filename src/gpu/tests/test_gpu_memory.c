/* The memory of textures: steady frames, reuse, large uploads and limits. */

#include <emp_internal/gpu.h>
#include <empennage/testkit.h>
#include <string.h>

enum {
    TARGET_SIZE = 8,
    LARGE = 1024,   /* A texture with this width and height has 4 MB. */
    TEXTURES = 2000 /* more than the limit */
};

static uint32_t pixels[LARGE * LARGE];
static uint32_t result_pixels[LARGE * LARGE];
static emp_gpu_target_t *target;

static VkRect2D make_area(uint32_t width, uint32_t height)
{
    return (VkRect2D){.extent = {width, height}};
}

static emp_result_t make_texture(uint32_t size, emp_gpu_texture_t **texture)
{
    const emp_gpu_texture_desc_t desc = {.width = size, .height = size, .format = VK_FORMAT_R8G8B8A8_UNORM};
    return emp_gpu_texture_create(&desc, texture);
}

static emp_result_t write_texture(emp_gpu_texture_t *texture, uint32_t size)
{
    return emp_gpu_texture_write(texture, make_area(size, size), pixels, size * sizeof(pixels[0]));
}

static bool has_content(emp_gpu_texture_t *texture)
{
    return emp_gpu_texture_read(texture, result_pixels, sizeof(result_pixels)) == EMP_OK &&
           memcmp(result_pixels, pixels, sizeof(pixels)) == 0;
}

static bool begin_frame(emp_gpu_frame_t *frame)
{
    return emp_gpu_frame_begin(target, TARGET_SIZE, TARGET_SIZE, frame) == EMP_OK;
}

/* Each frame writes to a texture, as for a new glyph, and copies it to a different texture. */
static bool draw_steady_frames(unsigned int count, emp_gpu_texture_t *source, emp_gpu_texture_t *destination)
{
    bool passed = true;
    for (unsigned int i = 0; i < count && passed; i++) {
        emp_gpu_frame_t frame;
        passed = write_texture(source, 256) == EMP_OK && begin_frame(&frame) && write_texture(source, 16) == EMP_OK &&
                 emp_gpu_copy(&frame, source, make_area(256, 256), destination) == EMP_OK &&
                 emp_gpu_frame_end(&frame, NULL, 0) == EMP_OK;
    }
    return passed;
}

static void check_steady_frames(void)
{
    emp_gpu_texture_t *source = NULL;
    emp_gpu_texture_t *destination = NULL;
    emp_check(make_texture(256, &source) == EMP_OK && make_texture(256, &destination) == EMP_OK, "two textures exist");
    emp_check(draw_steady_frames(20, source, destination), "the first frames have no error");
    const uint32_t gpu_allocations = emp_gpu_allocation_count();
    const uint64_t allocations = emp_test_allocation_count();
    emp_check(draw_steady_frames(200, source, destination), "the steady frames have no error");
    emp_check(gpu_allocations > 0U && emp_gpu_allocation_count() == gpu_allocations,
              "a steady frame allocates no Vulkan memory");
    emp_check(emp_test_allocation_count() == allocations, "a steady frame allocates no memory of the CPU");
    emp_gpu_texture_destroy(source);
    emp_gpu_texture_destroy(destination);
}

/* The window of the test is small, thus the largest object is a page of the glyph texture with 4 MB. */
static void check_small_app(void)
{
    lv_obj_t *label = lv_label_create(emp_test_screen());
    emp_check(emp_test_run(10) == EMP_OK, "the app draws text");
    const uint64_t bytes = emp_gpu_reserved_memory();
    emp_check(bytes > 0U && bytes <= 32U * 1024U * 1024U, "a small app reserves 32 MB of GPU memory or less");
    lv_obj_delete(label);
}

/* The same rule for the frames of an app */
static void check_steady_app(void)
{
    emp_check(emp_test_run(10) == EMP_OK, "the app draws the first frame");
    const uint32_t frames = emp_test_frame_count();
    const uint32_t allocations = emp_gpu_allocation_count();
    for (uint8_t i = 1; i <= 20U; i++) {
        lv_obj_set_style_bg_color(emp_test_screen(), lv_color_make(i, i, i), 0);
        emp_check(emp_test_run(10) == EMP_OK, "the app draws a changed color");
    }
    emp_check(emp_test_frame_count() == frames + 20U, "each change draws a frame");
    emp_check(emp_gpu_allocation_count() == allocations, "a steady frame of an app allocates no Vulkan memory");
}

/* Each frame uses its own large textures and destroys them. All textures together have 800 MB. The number of textures that the
 * GPU still uses depends on its speed, thus the test has a limit and not an exact number. */
static void check_reuse(void)
{
    bool passed = true;
    for (unsigned int i = 0; i < 100U && passed; i++) {
        emp_gpu_texture_t *source = NULL;
        emp_gpu_texture_t *destination = NULL;
        emp_gpu_frame_t frame;
        passed = begin_frame(&frame) && make_texture(LARGE, &source) == EMP_OK &&
                 make_texture(LARGE, &destination) == EMP_OK && write_texture(source, LARGE) == EMP_OK &&
                 emp_gpu_copy(&frame, source, make_area(LARGE, LARGE), destination) == EMP_OK;
        emp_gpu_texture_destroy(source);
        emp_gpu_texture_destroy(destination);
        passed = passed && emp_gpu_frame_end(&frame, NULL, 0) == EMP_OK;
    }
    emp_check(passed, "each frame can use new textures");
    emp_check(emp_gpu_reserved_memory() <= 128U * 1024U * 1024U,
              "the textures use the memory of the destroyed textures again");
}

/* Each large upload needs a new buffer in the active frame, while the GPU still uses the buffers of the last frames. */
static void check_uploads_in_one_frame(void)
{
    enum { COUNT = 8 };
    emp_gpu_texture_t *textures[COUNT] = {0};
    emp_gpu_frame_t frame;
    bool passed = begin_frame(&frame);
    for (size_t i = 0; i < COUNT && passed; i++) {
        pixels[0] = (uint32_t)i;
        passed = make_texture(LARGE, &textures[i]) == EMP_OK && write_texture(textures[i], LARGE) == EMP_OK;
    }
    emp_check(passed, "one frame can upload many large textures");
    emp_check(emp_gpu_frame_end(&frame, NULL, 0) == EMP_OK, "the frame ends");
    for (size_t i = 0; i < COUNT; i++) {
        pixels[0] = (uint32_t)i;
        emp_check(has_content(textures[i]), "each texture has its content");
        emp_gpu_texture_destroy(textures[i]);
    }
}

/* An app loads its images before the first frame. */
static void check_uploads_without_frame(void)
{
    emp_gpu_texture_t *texture = NULL;
    emp_check(make_texture(LARGE, &texture) == EMP_OK, "the texture exists");
    bool passed = true;
    for (uint32_t i = 0; i < 100U && passed; i++) {
        pixels[0] = i;
        passed = write_texture(texture, LARGE) == EMP_OK;
    }
    emp_check(passed, "many large uploads need no frame");
    emp_check(has_content(texture), "the texture has the content of the last upload");
    emp_gpu_texture_destroy(texture);
}

static void check_texture_limit(void)
{
    static emp_gpu_texture_t *textures[TEXTURES];
    size_t count = 0;
    emp_result_t result = EMP_OK;
    while (count < TEXTURES && result == EMP_OK) {
        result = make_texture(1, &textures[count]);
        count += result == EMP_OK ? 1U : 0U;
    }
    emp_check(result == EMP_ERROR_LIMIT_REACHED && count > 500U, "the number of textures has a limit");
    for (size_t i = 0; i < count; i++) {
        emp_gpu_texture_destroy(textures[i]);
    }
    emp_gpu_texture_t *texture = NULL;
    emp_check(make_texture(1, &texture) == EMP_OK, "after the release, a new texture is possible");
    emp_gpu_texture_destroy(texture);
}

int main(void)
{
    for (uint32_t i = 0; i < (uint32_t)LARGE * LARGE; i++) {
        pixels[i] = i * 2654435761U;
    }
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_check(emp_gpu_target_create(NULL, &target) == EMP_OK, "the target exists");
    check_small_app();
    check_steady_frames();
    check_steady_app();
    check_reuse();
    check_uploads_in_one_frame();
    check_uploads_without_frame();
    check_texture_limit();
    emp_gpu_target_destroy(target);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
