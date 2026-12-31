/* Acts as a coding agent: it starts the program empennage_mcp and apps, and speaks MCP with the program. With the argument
 * "failures" it checks only apps that do not answer. These checks wait for a long time, thus CTest runs them as a second test
 * at the same time. */

#include "../../platform/tests/socket_folder.h"
#include "program_client.h"

#include <empennage/testkit.h>

#include <SDL3/SDL_process.h>
#include <SDL3/SDL_timer.h>

#include <stdio.h>
#include <string.h>

/* --- Apps --- */

static SDL_Process *start_app(const char *name, const char *action)
{
    const char *const arguments[] = {EMP_TEST_APP, name, action, NULL};
    SDL_Process *app = SDL_CreateProcess(arguments, false);
    emp_check(app != NULL, "an app starts");
    return app;
}

/* The app has no time to remove its socket, as after a crash. */
static void kill_app(SDL_Process *app)
{
    emp_check(SDL_KillProcess(app, true) && SDL_WaitProcess(app, true, NULL), "the app ends");
    SDL_DestroyProcess(app);
}

/* --- The protocol without an app --- */

static void check_new_protocol(void)
{
    mcp_send("{'jsonrpc':'2.0','id':'d','method':'server/discover','params':{" NEW_META "}}");
    mcp_read();
    emp_check(mcp_has("{'jsonrpc':'2.0','id':'d','result':{'resultType':'complete',"
                  "'_meta':{'io.modelcontextprotocol/serverInfo':{'name':'empennage',") &&
                  mcp_has("'supportedVersions':['2026-07-28'],'capabilities':{'tools':{}},") &&
                  mcp_has("'ttlMs':60000,'cacheScope':'public'}}"),
              "the program tells its version of the protocol");
    mcp_send("{'jsonrpc':'2.0','id':1,'method':'tools/list','params':{" NEW_META "}}");
    mcp_read();
    emp_check(mcp_has("'id':1,'result':{'resultType':'complete',") && mcp_has("'tools':[{'name':'list_apps',") &&
                  mcp_has("'cacheScope':'public'"),
              "the list of the tools starts with the tool of the program");
    static const char *const tools[] = {"get_widget_tree", "get_selected_widget", "describe_widget", "get_theme",
                                        "get_screenshot",  "set_style",           "create_widget",   "remove_preview",
                                        "click",           "press_key",           "type_text",       "scroll",
                                        "get_log",         "wait_for"};
    for (size_t i = 0; i < sizeof(tools) / sizeof(tools[0]); i++) {
        emp_check(mcp_has(tools[i]), "the list has each tool");
    }
    emp_check(mcp_has("'required':['widget','style'],'additionalProperties':false},'annotations':{'readOnlyHint':false,"),
              "the list has the necessary arguments and the kind of the tool");
    emp_check(mcp_has("'required':['widget'],'additionalProperties':false},"
                      "'annotations':{'readOnlyHint':false,'destructiveHint':true,"),
              "the agent sees that a click can start a real action");
    mcp_send("{'jsonrpc':'2.0','id':2,'method':'tools/list','params':"
              "{'_meta':{'io.modelcontextprotocol/protocolVersion':'2030-01-01'}}}");
    mcp_read();
    emp_check(mcp_has("'error':{'code':-32022,") && mcp_has("'data':{'supported':['2026-07-28'],'requested':'2030-01-01'}"),
              "an unknown version is an error");
    mcp_send("{'jsonrpc':'2.0','id':2,'method':'tools/list','params':"
              "{'_meta':{'io.modelcontextprotocol/protocolVersion':'2026-07-28'}}}");
    mcp_read();
    emp_check(mcp_has("'error':{'code':-32602,") && mcp_has("clientCapabilities"), "a request without capabilities is an error");
    mcp_send("{'jsonrpc':'2.0','id':2,'method':'ping','params':{" NEW_META "}}");
    mcp_read();
    emp_check(mcp_has("'error':{'code':-32601,"), "the new protocol has no ping");
}

static void check_old_protocol(void)
{
    mcp_send("{'jsonrpc':'2.0','id':0,'method':'initialize','params':{'protocolVersion':'2025-11-25','capabilities':{},"
              "'clientInfo':{'name':'test','version':'1'}}}");
    mcp_read();
    emp_check(mcp_has("'id':0,'result':{'protocolVersion':'2025-11-25','capabilities':{'tools':{}},'serverInfo':{'name':"),
              "the old protocol starts");
    mcp_send("{'jsonrpc':'2.0','method':'notifications/initialized'}");
    mcp_send("{'jsonrpc':'2.0','id':5,'method':'ping'}");
    mcp_read();
    emp_check(mcp_has("{'jsonrpc':'2.0','id':5,'result':{}}"), "a notification has no answer");
    mcp_send("{'jsonrpc':'2.0','id':6,'method':'tools/list'}");
    mcp_read();
    emp_check(mcp_has("'result':{'tools':[") && strstr(mcp_answer(), "resultType") == NULL,
              "the old protocol has its own format");
}

static void check_errors(void)
{
    mcp_send("{'jsonrpc':'2.0','id':1,'method':'fly'}");
    mcp_read();
    emp_check(mcp_has("'id':1,'error':{'code':-32601,"), "an unknown method is an error");
    mcp_send("{'jsonrpc':'2.0','id':1,");
    mcp_read();
    emp_check(mcp_has("'id':null,'error':{'code':-32700,"), "invalid JSON is an error");
    mcp_send("{'jsonrpc':'2.0','id':{},'method':'ping'}");
    mcp_read();
    emp_check(mcp_has("'error':{'code':-32600,"), "a wrong id is an error");
    mcp_send("{'jsonrpc':'2.0','id':1,'method':'tools/call','params':{'name':'fly','arguments':{}}}");
    mcp_read();
    emp_check(mcp_has("'error':{'code':-32602,'message':'Unknown tool'"), "an unknown tool is an error");
    static char long_line[300 * 1024];
    (void)memset(long_line, 'x', sizeof(long_line));
    long_line[sizeof(long_line) - 1U] = '\n';
    mcp_send_text(long_line, sizeof(long_line));
    mcp_read();
    emp_check(mcp_has("too long"), "a message above the limit is an error");
    emp_check(!mcp_call("get_theme", "[]") && mcp_has("must be one object"), "the arguments must be an object");
    emp_check(!mcp_call("get_theme", "{'an_argument_with_a_name_that_is_longer_than_the_buffer_of_the_program':1}") &&
                  mcp_has("the names of the list"),
              "a long name of an argument is an error");
    emp_check(!mcp_call("get_theme", "{}") && mcp_has("No app runs. Start the app, then try again."), "no app is an error");
    emp_check(mcp_succeeds("list_apps", "{}") && mcp_has("'text':'[]'"), "the list of the apps is empty");
}

/* --- The protocol with apps --- */

static void check_tools(void)
{
    SDL_Process *app = start_app("First", "normal");
    emp_check(mcp_succeeds("get_widget_tree", "{}") && mcp_has("'text':'3 button \\'First\\''}"),
              "the program waits for an app that starts, and finds its widgets");
    emp_check(mcp_succeeds("list_apps", "{}") && mcp_has("\\'app\\':\\'First\\'") && mcp_has("\\'state\\':\\'ready\\'"),
              "the list has the app");
    emp_check(!mcp_call("get_selected_widget", "{}") && mcp_has("'isError':true"), "an error of a tool goes to the agent");
    emp_check(mcp_succeeds("describe_widget", "{'widget':1}"), "the agent reads the styles");
    emp_check(mcp_succeeds("get_theme", "{'app':'First'}") && mcp_has("EMP_BACKGROUND"), "the agent selects the app by its name");
    emp_check(mcp_succeeds("get_screenshot", "{}") && mcp_has("},{'type':'image','data':'iVBORw0KGgo") &&
                  mcp_has("'mimeType':'image/png'}"),
              "the agent gets an image");
    emp_check(mcp_succeeds("set_style", "{'widget':1,'style':{'pad':4}}"), "the agent changes a style");
    emp_check(mcp_succeeds("create_widget", "{'parent':1,'type':'label','text':'New \\'text\\''}"), "the agent makes a widget");
    emp_check(mcp_succeeds("get_widget_tree", "{}") && mcp_has("New "), "the new widget is in the app");
    emp_check(mcp_succeeds("wait_for", "{'until':'exists','role':'label','name':'New \\'text\\''}") && mcp_has("condition_true"),
              "the agent waits for a widget");
    emp_check(mcp_succeeds("wait_for", "{'until':'gone','role':'button','milliseconds':300}") && mcp_has("time_over"),
              "the time of a wait ends while the app is idle");
    emp_check(mcp_succeeds("remove_preview", "{}"), "the agent removes the previews");
    emp_check(mcp_succeeds("get_log", "{'level':'error'}") && mcp_has("\\'messages\\':[],"),
              "the agent reads the log, which has no error");
    emp_check(!mcp_call("click", "{'widget':1}") && mcp_has("does not allow input from an agent"),
              "the agent cannot click in an app that does not allow it");
    mcp_send("{'jsonrpc':'2.0','id':7,'method':'tools/call','params':{'name':'get_theme'}}");
    mcp_read();
    emp_check(mcp_has("'id':7,'result':{'content':[{'type':'text',") && mcp_has("'isError':false"),
              "the old protocol also calls tools");

    emp_check(mcp_succeeds("get_theme", "{}") && mcp_has("This is the app \\'First\\', process "), "the result names the app");

    kill_app(app);
    app = start_app("First", "normal");
    emp_check(mcp_succeeds("get_theme", "{}"), "the program finds the app after a restart, although the old socket is there");

    SDL_Process *second = start_app("Second", "normal");
    bool has_both = false;
    for (int i = 0; i < 100 && !has_both; i++) {
        SDL_Delay(50);
        has_both = mcp_call("list_apps", "{}") && strstr(mcp_answer(), "Second") != NULL;
    }
    emp_check(!mcp_call("get_theme", "{}") && mcp_has("More than one app runs.") && mcp_has("(First)") && mcp_has("(Second)"),
              "two apps need a selection");
    emp_check(mcp_succeeds("get_widget_tree", "{'app':'Second'}") && mcp_has("Second"), "the agent selects the second app");
    char arguments[64];
    const SDL_PropertiesID properties = SDL_GetProcessProperties(second);
    (void)snprintf(arguments, sizeof(arguments), "{'app':%d}",
                   (int)SDL_GetNumberProperty(properties, SDL_PROP_PROCESS_PID_NUMBER, 0));
    emp_check(mcp_succeeds("get_widget_tree", arguments) && mcp_has("Second"), "a process number selects an app");
    emp_check(!mcp_call("get_theme", "{'app':'Third'}") && mcp_has("does not run"), "an unknown app is an error");
    kill_app(second);
    second = start_app("Second", "normal");
    emp_check(mcp_succeeds("get_theme", "{'app':'Second'}"),
              "the program waits for the selected app, although the first one runs");
    kill_app(second);
    kill_app(app);
}

static void check_app_failures(void)
{
    SDL_Process *app = start_app("Old", "old");
    emp_check(!mcp_call("get_theme", "{}") && mcp_has("The app has Empennage 2.0.3"), "a different version is an error");
    kill_app(app);

    app = start_app("Blocked", "blocked");
    emp_check(!mcp_call("get_theme", "{}") && mcp_has("The app does not answer"), "a blocked app is an error");
    mcp_send("{'jsonrpc':'2.0','id':9,'method':'tools/call','params':{'name':'get_theme'}}");
    SDL_Delay(1000);
    kill_app(app);
    mcp_read();
    emp_check(mcp_has("The app ended during the call") && mcp_has("'isError':true"),
              "an app that ends during a call is an error");
}

int main(int argc, char **argv)
{
    const bool only_failures = argc > 1 && strcmp(argv[1], "failures") == 0;
    (void)emp_test_empty_socket_folder();
    if (!mcp_open(EMP_MCP_PROGRAM)) {
        return emp_check_exit_code();
    }
    if (only_failures) {
        check_app_failures();
    } else {
        check_new_protocol();
        check_old_protocol();
        check_errors();
        check_tools();
    }
    mcp_close();
    return emp_check_exit_code();
}
