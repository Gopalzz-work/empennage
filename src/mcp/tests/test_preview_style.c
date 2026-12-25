/* A preview style, and its removal. */

#include "agent.h"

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
                  agent_has("['w','EMP_FRACTION, 50 %','preview, base']") && agent_has("'preview, base'"),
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
                  agent_call("describe_widget", "{'widget':%u}", number) && agent_has("['h','10 steps, 40 px','preview, base']"),
              "after an error, the old preview stays");
    emp_check(agent_call("remove_preview", "{}") && agent_has("{'removed':1}"), "the agent removes the preview");
    frame_t after = frame_take();
    emp_check(frame_is_equal(before, &after), "the image is the same as before the preview");
    frame_release(&after);
}

static void check_equal_style(unsigned int number, const frame_t *before)
{
    emp_check(!agent_call("set_style", "{'widget':%u,'style':{'radius':'EMP_RADIUS_XL'}}", number) &&
                  agent_has_error("same values already"),
              "a style that the widget has already is an error");
    emp_check(agent_find("'styles':['card','round']") == number && strstr(agent_answer()->json.text, "preview") == NULL,
              "the widget has no preview");
    emp_check(!agent_call("remove_preview", "{'widget':%u}", number) && agent_has_error("no preview"),
              "the agent cannot remove a preview that does not exist");
    emp_check(agent_call("remove_preview", "{}") && agent_has("{'removed':0}"), "no preview is no error");
    frame_t after = frame_take();
    emp_check(frame_is_equal(before, &after), "the style of the app stays");
    frame_release(&after);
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

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    lv_obj_t *box = add_card(emp_test_screen());
    const unsigned int number = agent_find("'styles':['card','round']");
    frame_t before = frame_take();
    check_change(number, &before);
    check_equal_style(number, &before);
    check_wrong_styles(number);
    check_tracks(number);

    emp_check(agent_call("set_style", "{'widget':%u,'style':{'h':10}}", number), "the box has a preview");
    lv_obj_delete(box);
    emp_check(agent_call("remove_preview", "{}") && agent_has("{'removed':0}"),
              "the preview goes away together with its widget");
    frame_release(&before);
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
