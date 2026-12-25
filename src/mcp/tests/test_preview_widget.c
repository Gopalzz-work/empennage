/* New widgets as a preview, and their removal. */

#include "agent.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

static const emp_style_t page = {.name = "page", .flow = EMP_COLUMN, .gap = 2, .pad = 4};

static void check_types(unsigned int parent, const frame_t *before)
{
    static const char *const types[] = {
        "'type':'container','style':{'w':20,'h':10,'bg':'EMP_BLUE_500'}",
        "'type':'label','text':'Name','variant':'EMP_LABEL_HEADING'",
        "'type':'button','text':'Cancel','variant':'EMP_BUTTON_OUTLINE','size':'EMP_SIZE_LG','disabled':true",
        "'type':'checkbox','text':'Agree','checked':true",
        "'type':'switch','text':'Wi-Fi','checked':true",
        "'type':'slider','value':40,'style':{'w':50}",
        "'type':'select','items':['One','Two'],'value':1,'style':{'w':50}",
        "'type':'tabs','items':['First','Second'],'variant':'EMP_TABS_PILL'",
        "'type':'text_input','placeholder':'Your name','style':{'w':50}",
        "'type':'table','items':['Name','Size'],'value':20,'style':{'w':80,'h':40}",
    };
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
        emp_check(agent_call("create_widget", "{'parent':%u,%s}", parent, types[i]) && agent_has("'summary':"), types[i]);
        frame_t changed = frame_take();
        emp_check(!frame_is_equal(before, &changed), "the app shows the new widget");
        frame_release(&changed);
        emp_check(agent_call("remove_preview", "{}") && agent_has("{'removed':1}"), "the agent removes the widget");
        frame_t after = frame_take();
        emp_check(frame_is_equal(before, &after), "the image is the same as before the preview");
        frame_release(&after);
    }
}

static unsigned int create(unsigned int parent, const char *arguments)
{
    emp_check(agent_call("create_widget", "{'parent':%u,%s}", parent, arguments), "the agent makes a widget");
    return agent_widget();
}

static void check_nested(unsigned int parent, const frame_t *before)
{
    const unsigned int first = create(parent, "'type':'container','index':0,'style':{'flow':'EMP_ROW','w':50,'h':20}");
    const unsigned int second = create(first, "'type':'button','text':'Inner'");
    emp_check(agent_call("set_style", "{'widget':%u,'style':{'w':30}}", second) &&
                  agent_has("['w','30 steps, 120 px','MCP preview, base']"),
              "the agent changes the style of its own widget");
    const unsigned int third = create(parent, "'type':'label','text':'Last'");
    emp_check(agent_call("remove_preview", "{'widget':%u}", first) &&
                  !agent_call("describe_widget", "{'widget':%u}", second) && agent_has_error("does not exist") &&
                  agent_call("describe_widget", "{'widget':%u}", third),
              "a container goes away with the widgets in it, and the others stay");
    emp_check(agent_call("remove_preview", "{}") && agent_has("{'removed':1}"), "one widget is left");
    frame_t after = frame_take();
    emp_check(frame_is_equal(before, &after), "the image is the same as before the preview");
    frame_release(&after);

    (void)create(create(parent, "'type':'container'"), "'type':'label','text':'Inner'");
    emp_check(agent_call("remove_preview", "{}") && agent_has("{'removed':2}"), "all widgets go away at one time");
}

static void check_wrong(unsigned int parent)
{
    static const struct {
        const char *arguments;
        const char *error;
    } cases[] = {
        {"'type':'dialog'", "no type \"dialog\""},
        {"'type':'button','variant':'EMP_LABEL_TITLE'", "does not have the variant"},
        {"'type':'checkbox','variant':'EMP_BUTTON_GHOST'", "does not have the variant"},
        {"'type':'button','size':'large'", "does not have the size"},
        {"'type':'slider','value':101", "from 0 to 100"},
        {"'type':'slider','value':-1", "from 0 to 100"},
        {"'type':'label','index':9", "\"index\" must be"},
        {"'type':'select','items':[1]", "must be a text"},
        {"'type':'table'", "cannot make the widget"},
        {"'type':'label','style':{'wide':1}", "no field \"wide\""},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        emp_check(!agent_call("create_widget", "{'parent':%u,%s}", parent, cases[i].arguments) &&
                      agent_has_error(cases[i].error),
                  cases[i].arguments);
    }
    const unsigned int deleted = create(parent, "'type':'container'");
    emp_check(agent_call("remove_preview", "{}") &&
                  !agent_call("create_widget", "{'parent':%u,'type':'label'}", deleted) && agent_has_error("does not exist"),
              "the parent must exist");
}

/* A component reads its own widgets, thus a different widget at their place is an error. */
static void check_components(unsigned int parent)
{
    lv_obj_t *select = emp_select_create(emp_test_screen(), &(emp_select_desc_t){.items = (const char *const[]){"One", "Two"},
                                                                               .item_count = 2,
                                                                               .accessible_name = "Number"});
    emp_check(select != NULL && emp_test_run(0) == EMP_OK && emp_test_click(select) == EMP_OK &&
                  emp_test_run(300) == EMP_OK,
              "the user opens a select");
    emp_check(!agent_call("create_widget", "{'parent':%u,'type':'container','index':0}",
                          (unsigned int)agent_find("'styles':['select item")) &&
                  agent_has_error("a part of a component"),
              "a list item accepts no widget");
    lv_obj_delete(select);
    const unsigned int slider = create(parent, "'type':'slider'");
    emp_check(!agent_call("create_widget", "{'parent':%u,'type':'label'}", slider) &&
                  agent_has_error("a part of a component"),
              "a slider accepts no widget");
    emp_check(create(create(parent, "'type':'button'"), "'type':'label','text':'Icon'") != 0U, "a button accepts a widget");

    lv_obj_t *tabs = emp_tabs_create(emp_test_screen(), &(emp_tabs_desc_t){.tabs = (const emp_tab_t[]){{.text = "A"}},
                                                                         .tab_count = 1,
                                                                         .accessible_name = "Tabs"});
    static const emp_style_t inside = {.name = "inside panel"};
    lv_obj_t *box = tabs != NULL ? lv_obj_create(emp_tabs_panel(tabs, 0)) : NULL;
    emp_check(box != NULL && emp_style_apply(box, &inside) == EMP_OK &&
                  create((unsigned int)agent_find("'styles':['inside panel']"), "'type':'label'") != 0U,
              "a widget in the panel of a tab accepts a widget");
    emp_check(agent_call("remove_preview", "{}"), "the agent removes the preview");
    lv_obj_delete(tabs);

    lv_obj_t *dialog = emp_dialog_create(emp_test_screen(), &(emp_dialog_desc_t){.title = "Title"});
    lv_obj_t *content = dialog != NULL ? lv_obj_create(emp_dialog_content(dialog)) : NULL;
    emp_check(content != NULL && emp_style_apply(content, &inside) == EMP_OK &&
                  create((unsigned int)agent_find("'styles':['inside panel']"), "'type':'label'") != 0U,
              "a widget in the content of a dialog accepts a widget");
    emp_check(agent_call("remove_preview", "{}"), "the agent removes the preview");
    lv_obj_delete(dialog);
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_check(emp_style_apply(emp_test_screen(), &page) == EMP_OK, "the screen has a layout");
    emp_check(emp_label_create(emp_test_screen(), &(emp_label_desc_t){.text = "App"}) != NULL, "the app has a label");
    const unsigned int parent = agent_find("'styles':['page']");
    frame_t before = frame_take();
    check_types(parent, &before);
    check_nested(parent, &before);
    check_wrong(parent);
    check_components(parent);
    frame_t after = frame_take();
    emp_check(frame_is_equal(&before, &after), "an error leaves no widget");
    frame_release(&after);
    frame_release(&before);
    (void)create(parent, "'type':'label','text':'At the end'");
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the app stops with a preview");
    return emp_check_exit_code();
}
