#include "agent.h"

#include <emp_internal/memory.h>
#include <emp_internal/platform.h>
#include <empennage/testkit.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    TEXT_MAX = 4096,
    WAIT_STEP = 20 /* milliseconds */
};

static emp_mcp_answer_t answer;
static char last_tool[64];
static char last_arguments[TEXT_MAX];

static void replace_quotes(char *text)
{
    for (char *quote = strchr(text, '\''); quote != NULL; quote = strchr(quote, '\'')) {
        *quote = '"';
    }
}

bool agent_call(const char *tool, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    (void)vsnprintf(last_arguments, sizeof(last_arguments), format, arguments);
    va_end(arguments);
    (void)snprintf(last_tool, sizeof(last_tool), "%s", tool);
    replace_quotes(last_arguments);
    emp_mcp_answer_release(&answer);
    emp_mcp_run(last_tool, last_arguments, strlen(last_arguments), &answer);
    return answer.error[0] == '\0';
}

bool agent_wait(uint32_t milliseconds)
{
    for (uint32_t time = 0; time < milliseconds && answer.is_waiting; time += WAIT_STEP) {
        emp_check(emp_test_run(WAIT_STEP) == EMP_OK, "the app runs");
        emp_mcp_run(last_tool, last_arguments, strlen(last_arguments), &answer);
    }
    return !answer.is_waiting && answer.error[0] == '\0';
}

const emp_mcp_answer_t *agent_answer(void)
{
    return &answer;
}

static const char *json_text(void)
{
    return answer.json.text != NULL ? answer.json.text : "";
}

bool agent_has_error(const char *text)
{
    const bool has_error = answer.error[0] != '\0' && strstr(answer.error, text) != NULL;
    if (!has_error) {
        (void)printf("Expected the error \"%s\", got \"%s\" %s\n", text, answer.error, json_text());
    }
    return has_error;
}

bool agent_has(const char *text)
{
    char expected[TEXT_MAX];
    (void)snprintf(expected, sizeof(expected), "%s", text);
    replace_quotes(expected);
    const bool has_text = strstr(json_text(), expected) != NULL;
    if (!has_text) {
        (void)printf("Expected %s, got \"%s\" %s\n", expected, answer.error, json_text());
    }
    return has_text;
}

const char *agent_text(void)
{
    static char text[32768];
    emp_json_failure_t failure = {.result = EMP_OK};
    emp_json_t json = emp_json_open(json_text(), strlen(json_text()), 0, &failure);
    if (!emp_json_next(&json) || json.kind != EMP_JSON_STRING || !emp_json_copy_text(&json, json.start, text, sizeof(text))) {
        text[0] = '\0';
    }
    return text;
}

static uint32_t number_at(const char *place)
{
    return (uint32_t)strtoul(place, NULL, 10);
}

uint32_t agent_find(const char *text)
{
    static const char key[] = "{\"widget\":";
    if (!agent_call("get_widget_tree", "{'all':true}") || !agent_has(text)) {
        return 0;
    }
    char expected[TEXT_MAX];
    (void)snprintf(expected, sizeof(expected), "%s", text);
    replace_quotes(expected);
    const char *found = strstr(json_text(), expected);
    uint32_t number = 0;
    for (const char *place = strstr(json_text(), key); place != NULL && place < found; place = strstr(place + 1, key)) {
        number = number_at(place + strlen(key));
    }
    return number;
}

uint32_t agent_widget(void)
{
    static const char key[] = "\"widget\":";
    const char *place = strstr(json_text(), key);
    return place != NULL ? number_at(place + strlen(key)) : 0U;
}

void agent_end(void)
{
    emp_mcp_answer_release(&answer);
}

frame_t frame_take(void)
{
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a frame");
    lv_display_t *display = lv_obj_get_display(emp_test_screen());
    frame_t frame = {.size = (size_t)lv_display_get_horizontal_resolution(display) *
                             (size_t)lv_display_get_vertical_resolution(display) * 4U};
    frame.pixels = emp_alloc(frame.size);
    emp_check(frame.pixels != NULL &&
                  emp_platform_renderer()->read_frame(display, frame.pixels, frame.size) == EMP_OK,
              "the test reads the frame");
    return frame;
}

bool frame_is_equal(const frame_t *first, const frame_t *second)
{
    return first->pixels != NULL && second->pixels != NULL && first->size == second->size &&
           memcmp(first->pixels, second->pixels, first->size) == 0;
}

void frame_release(frame_t *frame)
{
    emp_free(frame->pixels);
    *frame = (frame_t){0};
}
