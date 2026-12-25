/* A preview style, and its removal. */

#include "agent.h"

#include <emp_internal/memory.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <string.h>

static const emp_style_t card = {.name = "card", .pad = 4, .w = 50, .h = 40, .bg = EMP_BLUE_500};
static const emp_style_t rounded = {.name = "round", .radius = EMP_RADIUS_XL};

static lv_obj_t *add_card(lv_obj_t *screen)
{
    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &card) == EMP_OK && emp_style_apply(box, &rounded) == EMP_OK, "the box has styles");
    return box;
}

static void check_change(unsigned int number, const frame_t *before)
{
    emp_check(agent_call("set_style",
                         "{'widget':%u,'style':{'w':'EMP_FRACTION(1, 2)','bg':'EMP_RED_500','bg.opacity':50,"
                         "'hover':{'bg':'EMP_RED_600'},'pad':2}}",
                         number) &&
                  agent_has("['w','EMP_FRACTION, 50 %','MCP preview, base']") && agent_has("'MCP preview, base'"),
              "the answer has the new values and their source");
    frame_t changed = frame_take();
    emp_check(!frame_is_equal(before, &changed), "the app shows the preview");
    frame_release(&changed);
    emp_check(agent_find("'preview':true") == number, "the tree shows which widget has a preview");

    emp_check(agent_call("set_style", "{'widget':%u,'style':{'h':10}}", number) && agent_has("'card, base'") &&
                  strstr(agent_answer()->json.text, "EMP_RED_500") == NULL,
              "a second style replaces the first one");
    emp_check(!agent_call("set_style", "{'widget':%u,'style':{'h':20,'padding':1}}", number) &&
                  agent_has_error("no field \"padding\"") &&
                  agent_call("describe_widget", "{'widget':%u}", number) && agent_has("['h','10 steps, 40 px','MCP preview, base']"),
              "after an error, the old preview stays");
    emp_check(agent_call("remove_preview", "{}") && agent_has("{'removed':1}"), "the agent removes the preview");
    frame_t after = frame_take();
    emp_check(frame_is_equal(before, &after), "the image is the same as before the preview");
    frame_release(&after);
}

/* emp_style_remove compares only the values. The removal of the preview must not remove an equal style of the app. */
static void check_equal_style(lv_obj_t *box, unsigned int number, const frame_t *before)
{
    static const emp_style_t selected = {.name = "selected", .bg = EMP_GREEN_500};
    emp_check(!agent_call("remove_preview", "{'widget':%u}", number) && agent_has_error("no preview") &&
                  agent_call("remove_preview", "{}") && agent_has("{'removed':0}"),
              "without a preview, there is nothing to remove");
    emp_check(agent_call("set_style", "{'widget':%u,'style':{'radius':'EMP_RADIUS_XL'}}", number) &&
                  agent_call("remove_preview", "{}"),
              "the preview is equal to a style of the app");
    frame_t after = frame_take();
    emp_check(frame_is_equal(before, &after), "the style of the app stays");
    frame_release(&after);

    emp_check(agent_call("set_style", "{'widget':%u,'style':{'bg':'EMP_GREEN_500'}}", number) &&
                  emp_style_apply(box, &selected) == EMP_OK && agent_call("remove_preview", "{}") &&
                  agent_find("'styles':['card','round','selected']") == number,
              "the app applies the same style after the preview, and keeps it");
    emp_check(emp_style_remove(box, &selected) == EMP_OK, "the app can remove its style");
}

static void check_wrong_styles(unsigned int number)
{
    emp_check(!agent_call("set_style", "{'widget':%u,'style':{}}", number) && agent_has_error("has no field"),
              "an empty style is an error");
    emp_check(!agent_call("set_style", "{'widget':%u,'style':{'hover':{'focus':{'pad':1}}}}", number) &&
                  agent_has_error("cannot contain"),
              "a block in a block is an error");
    emp_check(!agent_call("set_style", "{'widget':%u,'style':{'pad':true}}", number) &&
                  agent_has_error("a number or a text"),
              "a value with the wrong type is an error");
    emp_check(!agent_call("set_style", "{'widget':%u,'style':{'pad':[1,2]}}", number) &&
                  agent_has_error("too many values"),
              "a list for one value is an error");
    emp_check(!agent_call("set_style", "{'widget':%u,'style':{'foo':{}}}", number) && agent_has_error("\"foo\"") &&
                  !agent_call("set_style", "{'widget':%u,'style':{'foo':{'pad':1}}}", number) &&
                  agent_has_error("no block \"foo\"") &&
                  !agent_call("set_style", "{'widget':%u,'style':{'':{'pad':4},'bg':'EMP_PRIMARY'}}", number) &&
                  agent_has_error("no block") &&
                  !agent_call("set_style", "{'widget':%u,'style':{'col_tracks':[]}}", number) &&
                  agent_has_error("\"col_tracks\""),
              "an error names the block or the field");
    emp_check(!agent_call("set_style", "{'widget':%u,'style':{'hover':{'bg.opacity':50}}}", number) &&
                  agent_has_error("field hover.bg"),
              "an opacity without a color is an error that names the field");
    emp_check(agent_find("'type'") != 0U && strstr(agent_answer()->json.text, "preview") == NULL,
              "an error leaves no preview");
}

static void check_tracks(unsigned int number)
{
    emp_check(agent_call("set_style",
                         "{'widget':%u,'style':{'flow':'EMP_GRID','col_tracks':['EMP_FR(1)',10,'EMP_FIT']}}", number) &&
                  agent_has("EMP_FR(1), 10 steps, EMP_FIT"),
              "a list sets the columns of a grid");
    emp_check(agent_call("remove_preview", "{'widget':%u}", number), "the agent removes the preview of one widget");
}

static void delete_child(lv_event_t *event)
{
    lv_obj_t *child = lv_obj_get_child(lv_event_get_current_target_obj(event), 0);
    if (child != NULL) {
        lv_obj_delete(child);
    }
}

/* A container that makes its content again after each change of its size, as a responsive app does. */
static void check_deleted_by_app(lv_obj_t *screen)
{
    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_t *child = add_card(box);
    lv_obj_update_layout(box);
    const unsigned int number = agent_find("'styles':['card','round']");
    emp_check(lv_obj_get_child(box, 0) == child && number != 0U, "the box has a child");
    emp_check(lv_obj_add_event_cb(box, delete_child, LV_EVENT_SIZE_CHANGED, NULL) != NULL, "the app has a callback");
    emp_check(!agent_call("set_style", "{'widget':%u,'style':{'w':10}}", number) && agent_has_error("The app deleted"),
              "the app deletes the widget during the call");
    lv_obj_delete(box);
}

static bool fail_always(size_t size)
{
    (void)size;
    return true;
}

/* The widget has other styles, thus the removal of the preview needs memory for the style that remains. */
static void check_no_memory(unsigned int number, const frame_t *before)
{
    emp_check(agent_call("set_style", "{'widget':%u,'style':{'h':10}}", number), "the box has a preview");
    emp_memory_simulate_failure(fail_always);
    const bool is_removed = agent_call("remove_preview", "{}");
    emp_memory_simulate_failure(NULL);
    emp_check(!is_removed && agent_has_error("The preview style stays"), "without memory, the tool reports an error");
    emp_check(agent_call("remove_preview", "{}") && agent_has("{'removed':1}"), "a second call removes the preview");
    frame_t after = frame_take();
    emp_check(frame_is_equal(before, &after), "the image is the same as before the preview");
    frame_release(&after);
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    lv_obj_t *box = add_card(emp_test_screen());
    const unsigned int number = agent_find("'styles':['card','round']");
    frame_t before = frame_take();
    check_change(number, &before);
    check_equal_style(box, number, &before);
    check_wrong_styles(number);
    check_tracks(number);
    check_no_memory(number, &before);

    emp_check(agent_call("set_style", "{'widget':%u,'style':{'h':10}}", number), "the box has a preview");
    lv_obj_delete(box);
    emp_check(agent_call("remove_preview", "{}") && agent_has("{'removed':0}"),
              "the preview goes away together with its widget");
    check_deleted_by_app(emp_test_screen());
    frame_release(&before);
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
