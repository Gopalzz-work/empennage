/* The GPU memory is full while a window changes its size. The window gets a new and empty image later, and the next frame must
 * draw all of it, also if only one widget changed. */

#include <emp_internal/gpu.h>
#include <emp_internal/platform.h>
#include <emp_internal/render_driver.h>
#include <empennage/testkit.h>
#include <lvgl.h>

enum { WIDTH = 300, HEIGHT = 200, BACKGROUND = 0x336699, TEXTURES_MAX = 512 };

static emp_gpu_texture_t *textures[TEXTURES_MAX];
static size_t texture_count;

/* The large textures fill the blocks of the GPU memory, and the small ones fill the rest. */
static void fill_memory(void)
{
    static const uint32_t sizes[] = {4096, 2048, 1024, 256, 64};
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        const emp_gpu_texture_desc_t desc = {.width = sizes[i], .height = sizes[i], .format = VK_FORMAT_R8G8B8A8_UNORM};
        emp_result_t result = EMP_OK;
        while (result == EMP_OK && texture_count < TEXTURES_MAX) {
            result = emp_gpu_texture_create(&desc, &textures[texture_count]);
            texture_count += result == EMP_OK ? 1U : 0U;
        }
        emp_check(result == EMP_ERROR_LIMIT_REACHED, "the memory of the GPU is full");
    }
}

static bool shows_background(void)
{
    static uint8_t pixels[WIDTH * HEIGHT * 4];
    if (emp_platform_renderer()->read_frame(lv_obj_get_display(emp_test_screen()), pixels, sizeof(pixels)) != EMP_OK) {
        return false;
    }
    /* The box covers the top left corner. */
    const size_t last = sizeof(pixels) - 4U;
    const uint32_t color = (uint32_t)pixels[last] << 16U | (uint32_t)pixels[last + 1U] << 8U | pixels[last + 2U];
    return color == BACKGROUND && pixels[last + 3U] == 255U;
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 100, .height = 80}) == EMP_OK, "the test app starts");
    lv_obj_set_style_bg_color(emp_test_screen(), lv_color_hex(BACKGROUND), 0);
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, 20, 20);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    emp_check(emp_test_run(20) == EMP_OK, "the app draws");

    fill_memory();
    emp_check(emp_test_resize(WIDTH, HEIGHT) == EMP_OK && emp_test_run(20) == EMP_OK, "the window changes its size");
    emp_check(!shows_background(), "the window has no image");
    for (size_t i = 0; i < texture_count; i++) {
        emp_gpu_texture_destroy(textures[i]);
    }

    lv_obj_set_style_bg_color(box, lv_color_hex(0xEF4444), 0);
    emp_check(emp_test_run(100) == EMP_OK && shows_background(), "a small change draws the full window again");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
