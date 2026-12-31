/* The renderer makes a Vulkan pipeline when a frame needs it for the first time. This frame is complete, also if the driver
 * returned an error before. */

#include "failing_app.h"
#include "image_data.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <stdlib.h>
#include <string.h>

/* The pipelines that the items of this test need */
enum {
    FIRST_PIPELINES = 2,  /* the boxes and the letters of the label and the button */
    SCENE_PIPELINES = 3,  /* an image, a mask and a line */
    BLUR_PIPELINES = 2,   /* the blur of one direction, and the mix with the original pixels */
    SCENE_LEFT = 100      /* pixels. The label and the button are on the left. */
};

typedef enum glass { NO_GLASS, CLEAR_GLASS, BLURRED_GLASS } glass_t;

static vulkan_spy_t *spy;
static image_data_t picture;
static lv_obj_t *scene;
static uint8_t complete_frame[FRAME_SIZE]; /* the UI with the scene and blurred glass */
static uint8_t clear_frame[FRAME_SIZE];    /* the same with clear glass */
static uint8_t actual[FRAME_SIZE];

/* --- The scene --- */

static lv_obj_t *add_box(lv_obj_t *parent, const lv_area_t *area, uint32_t color, lv_opa_t opa)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, area->x1, area->y1);
    lv_obj_set_size(box, lv_area_get_width(area), lv_area_get_height(area));
    lv_obj_set_style_bg_color(box, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(box, opa, 0);
    return box;
}

/* Adds all items at once, thus one frame needs all of their pipelines for the first time. */
static void add_scene(glass_t glass)
{
    static const lv_point_precise_t points[] = {{4, 100}, {90, 60}};
    lv_obj_t *layer = lv_display_get_layer_top(lv_obj_get_display(emp_test_screen())); /* It has no padding. */
    scene = add_box(layer, &(lv_area_t){SCENE_LEFT, 0, FAILING_APP_WIDTH - 1, FAILING_APP_HEIGHT - 1},
                    0xF4F4F5, LV_OPA_COVER);
    lv_obj_t *image = lv_image_create(scene);
    lv_image_set_src(image, &picture.image);
    lv_obj_set_pos(image, 6, 6);

    lv_obj_t *clipped = add_box(scene, &(lv_area_t){50, 6, 89, 45}, 0x27272A, LV_OPA_COVER);
    lv_obj_set_style_radius(clipped, 16, 0);
    lv_obj_set_style_clip_corner(clipped, true, 0);
    (void)add_box(clipped, &(lv_area_t){0, 0, 19, 19}, 0xEC4899, LV_OPA_COVER);

    lv_obj_t *line = lv_line_create(scene);
    lv_line_set_points(line, points, 2);
    lv_obj_set_style_line_width(line, 5, 0);
    lv_obj_set_style_line_color(line, lv_color_hex(0x2563EB), 0);

    if (glass != NO_GLASS) {
        lv_obj_t *pane = add_box(scene, &(lv_area_t){20, 20, 69, 89}, 0xFFFFFF, LV_OPA_20);
        lv_obj_set_style_radius(pane, 8, 0);
        lv_obj_set_style_blur_radius(pane, glass == BLURRED_GLASS ? 6 : 0, 0);
        lv_obj_set_style_blur_backdrop(pane, true, 0);
    }
}

static void remove_scene(void)
{
    lv_obj_delete(scene);
    emp_check(emp_test_run(10) == EMP_OK && failing_app_shows_ui(), "the app shows its first UI again");
}

static bool shows(const uint8_t *expected)
{
    return failing_app_capture(actual) && memcmp(actual, expected, FRAME_SIZE) == 0;
}

/* The items on the left do not need the pipelines of the scene. */
static bool shows_first_items(const uint8_t *expected)
{
    bool is_equal = failing_app_capture(actual);
    for (size_t y = 0; y < FAILING_APP_HEIGHT && is_equal; y++) {
        const size_t row = y * FAILING_APP_WIDTH * 4U;
        is_equal = memcmp(&actual[row], &expected[row], SCENE_LEFT * 4U) == 0;
    }
    return is_equal;
}

/* A reset removes all pipelines, and the first UI needs only two of them again. The reset is the first try of a new series. */
static void forget_pipelines(void)
{
    const unsigned int before = spy->pipelines;
    emp_check(emp_test_run(STABLE_TIME) == EMP_OK && emp_test_reset_gpu() == EMP_OK && emp_test_run(100) == EMP_OK &&
                  failing_app_shows_ui(),
              "the driver resets");
    emp_check(spy->pipelines - before == FIRST_PIPELINES, "the renderer makes only the pipelines of the first UI again");
}

/* --- Pipelines without an error --- */

static void check_first_frame(void)
{
    emp_check(spy->pipelines == FIRST_PIPELINES, "the first UI needs two pipelines");
    const uint32_t frames = emp_test_frame_count();
    add_scene(BLURRED_GLASS);
    emp_check(emp_test_run(0) == EMP_OK && emp_test_frame_count() - frames == 1U && failing_app_capture(complete_frame),
              "the app draws one frame with the new items");
    emp_check(spy->pipelines == FIRST_PIPELINES + SCENE_PIPELINES + BLUR_PIPELINES, "the frame makes their pipelines");
    emp_check_image("first_use");
    (void)lv_obj_invalidate(emp_test_screen());
    emp_check(emp_test_run(10) == EMP_OK && shows(complete_frame), "the first frame has the same items as a later one");
    emp_check(spy->pipelines == FIRST_PIPELINES + SCENE_PIPELINES + BLUR_PIPELINES, "a later frame makes no pipeline");
}

static void check_reset(void)
{
    const unsigned int before = spy->pipelines;
    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(100) == EMP_OK && shows(complete_frame),
              "the driver resets while the app shows all items");
    emp_check(spy->pipelines - before == FIRST_PIPELINES + SCENE_PIPELINES + BLUR_PIPELINES,
              "the renderer makes each pipeline again one time");
    remove_scene();
}

static void check_without_blur(void)
{
    forget_pipelines();
    const unsigned int before = spy->pipelines;
    add_scene(NO_GLASS);
    emp_check(emp_test_run(100) == EMP_OK && spy->pipelines - before == SCENE_PIPELINES,
              "an app without a blur does not make its pipelines");
    remove_scene();
    add_scene(CLEAR_GLASS);
    emp_check(emp_test_run(100) == EMP_OK && failing_app_capture(clear_frame) &&
                  spy->pipelines - before == SCENE_PIPELINES,
              "a blur without a radius does not make them either");
    emp_check(memcmp(clear_frame, complete_frame, FRAME_SIZE) != 0, "the blur is visible");
    remove_scene();
}

/* --- Pipelines with an error --- */

/* skip is the number of calls before the error. Returns false if the frame did not call the function so often. */
static bool check_failure(const failure_t *failure, unsigned int skip)
{
    forget_pipelines();
    spy->failing_function = failure->function;
    spy->failure = (vulkan_spy_fault_t){failure->result, 1};
    spy->failure_skip = skip;
    add_scene(BLURRED_GLASS);
    emp_check(emp_test_run(100) == EMP_OK, "the app continues");
    const bool failed = spy->failure.count == 0U;
    spy->failing_function = NULL;
    spy->failure_skip = 0;
    if (!shows(complete_frame)) {
        SDL_Log("%s, call %u, error %d", failure->function, skip + 1U, (int)failure->result);
        emp_check(false, "the renderer draws the frame again with all items");
    }
    remove_scene();
    return failed;
}

static void check_failures(void)
{
    static const struct {
        failure_t failure;
        unsigned int calls; /* The error comes at each of the first calls, one after the other. */
    } failures[] = {
        {{"vkCreateShaderModule", VK_ERROR_OUT_OF_DEVICE_MEMORY}, 2},
        {{"vkCreatePipelineLayout", VK_ERROR_OUT_OF_HOST_MEMORY}, 1},
        {{"vkCreateGraphicsPipelines", VK_ERROR_OUT_OF_DEVICE_MEMORY}, SCENE_PIPELINES + BLUR_PIPELINES},
        {{"vkCreateGraphicsPipelines", VK_ERROR_DEVICE_LOST}, 1},
    };
    for (size_t i = 0; i < sizeof(failures) / sizeof(failures[0]); i++) {
        for (unsigned int skip = 0; skip < failures[i].calls; skip++) {
            emp_check(check_failure(&failures[i].failure, skip), failures[i].failure.function);
        }
    }
}

/* The driver never makes the pipelines after the first ones that skip lets through. The app then continues without the
 * items that need them. */
static void start_lasting_failure(unsigned int skip)
{
    forget_pipelines();
    spy->failing_function = "vkCreateGraphicsPipelines";
    spy->failure = (vulkan_spy_fault_t){VK_ERROR_OUT_OF_DEVICE_MEMORY, UINT32_MAX};
    spy->failure_skip = skip;
    const uint32_t frames = emp_test_frame_count();
    add_scene(BLURRED_GLASS);
    emp_check(emp_test_run(60000) == EMP_OK, "a frame without some items is not an error for the app");
    emp_check(emp_test_frame_count() - frames <= 14U, "the renderer limits the number of new frames");
}

static void stop_lasting_failure(void)
{
    spy->failing_function = NULL;
    spy->failure_skip = 0;
    (void)lv_obj_invalidate(emp_test_screen());
    emp_check(emp_test_run(10) == EMP_OK && shows(complete_frame), "the next frame shows all items");
    remove_scene();
}

static void check_lasting_failures(void)
{
    start_lasting_failure(0);
    emp_check(shows_first_items(complete_frame), "the items with a pipeline stay visible");
    stop_lasting_failure();
    start_lasting_failure(SCENE_PIPELINES);
    emp_check(shows(clear_frame), "without its first pipeline, a blur changes nothing");
    stop_lasting_failure();
    start_lasting_failure(SCENE_PIPELINES + 1U);
    emp_check(shows(clear_frame), "without its second pipeline, a blur changes nothing");
    stop_lasting_failure();
}

/* --- Subpixel text --- */

/* Starts an app that shows only a text, runs it for time milliseconds and copies its frame. */
static void show_text(emp_subpixel_t order, uint32_t time, uint8_t *pixels)
{
    const emp_test_desc_t desc = {
        .config.subpixel_text = order, .width = FAILING_APP_WIDTH, .height = FAILING_APP_HEIGHT};
    emp_check(SDL_SetHint(SDL_HINT_VULKAN_LIBRARY, getenv("EMP_TEST_VULKAN_SPY")) && emp_test_start(&desc) == EMP_OK,
              "the test app starts");
    emp_check(emp_label_create(emp_test_screen(), &(emp_label_desc_t){.text = "Altitude"}) != NULL &&
                  emp_test_run(time) == EMP_OK && failing_app_capture(pixels),
              "the app shows a text");
}

static void check_subpixel_text(void)
{
    static uint8_t grayscale[FRAME_SIZE];
    static uint8_t subpixel[FRAME_SIZE];
    show_text(EMP_SUBPIXEL_OFF, 100, grayscale);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    unsigned int before = spy->pipelines;
    show_text(EMP_SUBPIXEL_RGB, 100, subpixel);
    emp_renderer_info_t info = {0};
    emp_check(emp_renderer_info(&info) == EMP_OK, "the app can ask for the renderer");
    emp_check(spy->pipelines - before == 2U, "a text needs one pipeline, and the background needs one");
    emp_check(!info.dual_source_blending || memcmp(subpixel, grayscale, FRAME_SIZE) != 0, "the text has subpixels");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");

    if (info.dual_source_blending) {
        before = spy->pipelines;
        spy->failing_function = "vkCreateGraphicsPipelines";
        spy->failure = (vulkan_spy_fault_t){VK_ERROR_OUT_OF_DEVICE_MEMORY, 1};
        spy->failure_skip = 1; /* The background has the first pipeline. */
        show_text(EMP_SUBPIXEL_RGB, 0, actual);
        emp_check(spy->failure.count == 0U && memcmp(actual, grayscale, FRAME_SIZE) == 0,
                  "the frame with the error has grayscale text");
        emp_check(emp_test_run(100) == EMP_OK && shows(subpixel), "the renderer draws the text again with subpixels");
        spy->failing_function = NULL;
        emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    }
}

int main(void)
{
    make_image(&picture, LV_COLOR_FORMAT_ARGB8888);
    spy = failing_app_start();
    if (spy != NULL) {
        check_first_frame();
        check_reset();
        check_without_blur();
        check_failures();
        check_lasting_failures();
        failing_app_stop();
        check_subpixel_text();
    }
    return emp_check_exit_code();
}
