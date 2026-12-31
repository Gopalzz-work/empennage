/* A coding agent uses the gallery itself, through the program empennage_mcp and with both versions of the protocol. */

#include "../../../src/mcp/tests/program_client.h"
#include "../../../src/platform/tests/socket_folder.h"

#include <empennage/testkit.h>

#include <SDL3/SDL_process.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef bool (*call_fn_t)(const char *tool, const char *arguments);

/* Returns the number of the widget that has this text in the tree. The JSON of a tool is a string in the JSON of the protocol,
 * thus it has \\" in place of ". */
static unsigned long find(call_fn_t call, const char *text)
{
    static const char key[] = "{\\\"widget\\\":";
    unsigned long number = 0;
    if (call("get_widget_tree", "{}") && mcp_has(text)) {
        const char *place = strstr(mcp_answer(), key);
        char expected[128];
        (void)snprintf(expected, sizeof(expected), "%s", text);
        for (char *quote = strchr(expected, '\''); quote != NULL; quote = strchr(quote, '\'')) {
            *quote = '"';
        }
        const char *found = strstr(mcp_answer(), expected);
        while (place != NULL && place < found) {
            number = strtoul(place + strlen(key), NULL, 10);
            place = strstr(place + 1, key);
        }
    }
    emp_check(number != 0U, "the tree has the widget");
    return number;
}

static bool click(call_fn_t call, unsigned long widget)
{
    char arguments[48];
    (void)snprintf(arguments, sizeof(arguments), "{'widget':%lu}", widget);
    return call("click", arguments) || mcp_has("'isError':false");
}

/* page_text is only on the page of the item, and this page is not open. */
static void check_gallery(call_fn_t call, const char *item, const char *page_text, bool becomes_dark)
{
    emp_check(call("get_widget_tree", "{}") && strstr(mcp_answer(), page_text) == NULL, "the page is not open");
    emp_check(click(call, find(call, item)), "the agent clicks an item of the menu");
    emp_check(call("get_widget_tree", "{}") && mcp_has(page_text), "the page is open");

    emp_check(click(call, find(call, "\\'name\\':\\'Dark theme\\'")) &&
                  mcp_has(becomes_dark ? "\\'value\\':true}" : "\\'value\\':false}"),
              "the answer has the new value of the switch");
    emp_check(call("get_theme", "{}") && (strstr(mcp_answer(), "EMP_BACKGROUND\\\":\\\"#FFFFFFFF") == NULL) == becomes_dark,
              "the theme changes");
}

int main(void)
{
    (void)emp_test_empty_socket_folder();
    const char *const arguments[] = {EMP_GALLERY, NULL};
    SDL_Process *gallery = SDL_CreateProcess(arguments, false);
    emp_check(gallery != NULL, "the gallery starts");
    if (gallery != NULL && mcp_open(EMP_MCP_PROGRAM)) {
        check_gallery(mcp_call, "\\'name\\':\\'Slider\\'", "Sets a number in a range.", true);
        check_gallery(mcp_call_old, "\\'name\\':\\'Text input\\'", "One line of text.", false);
        mcp_close();
        emp_check(SDL_KillProcess(gallery, true) && SDL_WaitProcess(gallery, true, NULL), "the gallery ends");
    }
    SDL_DestroyProcess(gallery);
    return emp_check_exit_code();
}
