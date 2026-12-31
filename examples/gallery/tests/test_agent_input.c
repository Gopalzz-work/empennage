/* A coding agent uses the gallery itself, through the program empennage_mcp and with both versions of the protocol. */

#include "../../../src/mcp/tests/program_client.h"
#include "../../../src/platform/tests/socket_folder.h"
#include "gallery.h"

#include <empennage/testkit.h>

#include <SDL3/SDL_process.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef bool (*call_fn_t)(const char *tool, const char *arguments);

/* Returns the number of the first widget with this role and this name. The menu comes before the page. The result of the tool is a line, for example: 6 button
 * "Colors" */
static unsigned long find(call_fn_t call, const char *role, const char *name)
{
    static const char text[] = "\"text\":\"";
    char arguments[96];
    (void)snprintf(arguments, sizeof(arguments), "{'role':'%s','name':'%s'}", role, name);
    const char *line = call("get_widget_tree", arguments) ? strstr(mcp_answer(), text) : NULL;
    const unsigned long number = line != NULL ? strtoul(line + strlen(text), NULL, 10) : 0UL;
    emp_check(number != 0U, "the tree has the widget");
    return number;
}

static bool click(call_fn_t call, unsigned long widget)
{
    char arguments[48];
    (void)snprintf(arguments, sizeof(arguments), "{'widget':%lu}", widget);
    return call("click", arguments) || mcp_has("'isError':false");
}

/* The text of a page is only on this page. The page must not be open. */
static void check_page(call_fn_t call, const gallery_page_t *page)
{
    emp_check(call("get_widget_tree", "{}") && strstr(mcp_answer(), page->text) == NULL, "the page is not open");
    emp_check(click(call, find(call, "button", page->title)), "the agent clicks an item of the menu");
    emp_check(call("get_widget_tree", "{}") && mcp_has(page->text), page->title);
}

static void check_theme(call_fn_t call, bool becomes_dark)
{
    emp_check(click(call, find(call, "switch", "Dark theme")) &&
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
        /* The first page is open at the start, thus it is the last one here. */
        const size_t count = gallery_page_count();
        for (size_t i = 1; i <= count; i++) {
            check_page(i % 2U == 0U ? mcp_call : mcp_call_old, gallery_page_at(i % count));
        }
        check_theme(mcp_call, true);
        check_theme(mcp_call_old, false);
        mcp_close();
        emp_check(SDL_KillProcess(gallery, true) && SDL_WaitProcess(gallery, true, NULL), "the gallery ends");
    }
    SDL_DestroyProcess(gallery);
    return emp_check_exit_code();
}
