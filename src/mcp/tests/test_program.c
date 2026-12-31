/* Acts as a coding agent: it starts the program empennage_mcp and apps, and speaks MCP with the program. With the argument
 * "failures" it checks only apps that do not answer. These checks wait for a long time, thus CTest runs them as a second test
 * at the same time. */

#include "../../platform/tests/socket_folder.h"

#include <empennage/testkit.h>

#include <SDL3/SDL_process.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_timer.h>

#include <stdio.h>
#include <string.h>

enum {
    LINE_SIZE = 1024 * 1024,
    TEXT_SIZE = 2048,
    ANSWER_TIME = 30000 /* milliseconds */
};

#define NEW_META "'_meta':{'io.modelcontextprotocol/protocolVersion':'2026-07-28','io.modelcontextprotocol/clientCapabilities':{}}"

static SDL_Process *program;
static char line[LINE_SIZE]; /* the last answer */

/* --- The connection to the program --- */

static void replace_quotes(char *text)
{
    for (char *quote = strchr(text, '\''); quote != NULL; quote = strchr(quote, '\'')) {
        *quote = '"';
    }
}

static void send_text(const char *text, size_t length)
{
    SDL_IOStream *input = SDL_GetProcessInput(program);
    size_t sent = 0;
    const uint64_t end = SDL_GetTicks() + ANSWER_TIME;
    while (sent < length && SDL_GetTicks() < end) {
        const size_t count = SDL_WriteIO(input, text + sent, length - sent);
        sent += count;
        if (count == 0U) {
            SDL_Delay(1);
        }
    }
    emp_check(sent == length && SDL_FlushIO(input), "the program reads the message");
}

/* Sends one line. The text has ' in place of ". */
static void send_line(const char *message)
{
    char text[TEXT_SIZE];
    (void)SDL_strlcpy(text, message, sizeof(text) - 1U);
    replace_quotes(text);
    const size_t length = strlen(text);
    text[length] = '\n';
    send_text(text, length + 1U);
}

/* Reads the next line. */
static void read_answer(void)
{
    SDL_IOStream *output = SDL_GetProcessOutput(program);
    size_t length = 0;
    const uint64_t end = SDL_GetTicks() + ANSWER_TIME;
    while ((length == 0U || line[length - 1U] != '\n') && length < LINE_SIZE - 1U && SDL_GetTicks() < end) {
        const size_t count = SDL_ReadIO(output, line + length, LINE_SIZE - 1U - length);
        length += count;
        if (count == 0U) {
            SDL_Delay(1);
        }
    }
    line[length] = '\0';
    emp_check(length > 0U && strchr(line, '\n') == line + length - 1U, "the answer is one line");
}

static bool has(const char *text)
{
    char expected[TEXT_SIZE];
    (void)snprintf(expected, sizeof(expected), "%s", text);
    replace_quotes(expected);
    const bool found = strstr(line, expected) != NULL;
    if (!found) {
        (void)printf("Expected %s, got %.1500s\n", expected, line);
    }
    return found;
}

/* Calls a tool with the new protocol. Returns true if it succeeded. */
static bool call(const char *tool, const char *arguments)
{
    char text[TEXT_SIZE];
    (void)snprintf(text, sizeof(text),
                   "{'jsonrpc':'2.0','id':'c','method':'tools/call','params':{" NEW_META ",'name':'%s','arguments':%s}}", tool,
                   arguments);
    send_line(text);
    read_answer();
    emp_check(has("{'jsonrpc':'2.0','id':'c','result':{'resultType':'complete',") && has("'content':[{'type':'text','text':'"),
              "the tool has a result");
    return strstr(line, "\"isError\":false") != NULL;
}

/* As call, but it shows the error of the tool. */
static bool succeeds(const char *tool, const char *arguments)
{
    return call(tool, arguments) || has("'isError':false");
}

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
    send_line("{'jsonrpc':'2.0','id':'d','method':'server/discover','params':{" NEW_META "}}");
    read_answer();
    emp_check(has("{'jsonrpc':'2.0','id':'d','result':{'resultType':'complete',"
                  "'_meta':{'io.modelcontextprotocol/serverInfo':{'name':'empennage',") &&
                  has("'supportedVersions':['2026-07-28'],'capabilities':{'tools':{}},") &&
                  has("'ttlMs':60000,'cacheScope':'public'}}"),
              "the program tells its version of the protocol");
    send_line("{'jsonrpc':'2.0','id':1,'method':'tools/list','params':{" NEW_META "}}");
    read_answer();
    emp_check(has("'id':1,'result':{'resultType':'complete',") && has("'tools':[{'name':'list_apps',") && has("'cacheScope':'public'"),
              "the list of the tools starts with the tool of the program");
    static const char *const tools[] = {"get_widget_tree", "get_selected_widget", "describe_widget", "get_theme",
                                        "get_screenshot",  "set_style",           "create_widget",   "remove_preview",
                                        "wait_for",        "get_log"};
    for (size_t i = 0; i < sizeof(tools) / sizeof(tools[0]); i++) {
        emp_check(has(tools[i]), "the list has each tool");
    }
    emp_check(has("'required':['widget','style'],'additionalProperties':false},'annotations':{'readOnlyHint':false,"),
              "the list has the necessary arguments and the kind of the tool");
    send_line("{'jsonrpc':'2.0','id':2,'method':'tools/list','params':"
              "{'_meta':{'io.modelcontextprotocol/protocolVersion':'2030-01-01'}}}");
    read_answer();
    emp_check(has("'error':{'code':-32022,") && has("'data':{'supported':['2026-07-28'],'requested':'2030-01-01'}"),
              "an unknown version is an error");
    send_line("{'jsonrpc':'2.0','id':2,'method':'tools/list','params':"
              "{'_meta':{'io.modelcontextprotocol/protocolVersion':'2026-07-28'}}}");
    read_answer();
    emp_check(has("'error':{'code':-32602,") && has("clientCapabilities"), "a request without capabilities is an error");
    send_line("{'jsonrpc':'2.0','id':2,'method':'ping','params':{" NEW_META "}}");
    read_answer();
    emp_check(has("'error':{'code':-32601,"), "the new protocol has no ping");
}

static void check_old_protocol(void)
{
    send_line("{'jsonrpc':'2.0','id':0,'method':'initialize','params':{'protocolVersion':'2025-11-25','capabilities':{},"
              "'clientInfo':{'name':'test','version':'1'}}}");
    read_answer();
    emp_check(has("'id':0,'result':{'protocolVersion':'2025-11-25','capabilities':{'tools':{}},'serverInfo':{'name':"),
              "the old protocol starts");
    send_line("{'jsonrpc':'2.0','method':'notifications/initialized'}");
    send_line("{'jsonrpc':'2.0','id':5,'method':'ping'}");
    read_answer();
    emp_check(has("{'jsonrpc':'2.0','id':5,'result':{}}"), "a notification has no answer");
    send_line("{'jsonrpc':'2.0','id':6,'method':'tools/list'}");
    read_answer();
    emp_check(has("'result':{'tools':[") && strstr(line, "resultType") == NULL, "the old protocol has its own format");
}

static void check_errors(void)
{
    send_line("{'jsonrpc':'2.0','id':1,'method':'fly'}");
    read_answer();
    emp_check(has("'id':1,'error':{'code':-32601,"), "an unknown method is an error");
    send_line("{'jsonrpc':'2.0','id':1,");
    read_answer();
    emp_check(has("'id':null,'error':{'code':-32700,"), "invalid JSON is an error");
    send_line("{'jsonrpc':'2.0','id':{},'method':'ping'}");
    read_answer();
    emp_check(has("'error':{'code':-32600,"), "a wrong id is an error");
    send_line("{'jsonrpc':'2.0','id':1,'method':'tools/call','params':{'name':'fly','arguments':{}}}");
    read_answer();
    emp_check(has("'error':{'code':-32602,'message':'Unknown tool'"), "an unknown tool is an error");
    static char long_line[300 * 1024];
    (void)memset(long_line, 'x', sizeof(long_line));
    long_line[sizeof(long_line) - 1U] = '\n';
    send_text(long_line, sizeof(long_line));
    read_answer();
    emp_check(has("too long"), "a message above the limit is an error");
    emp_check(!call("get_theme", "[]") && has("must be one object"), "the arguments must be an object");
    emp_check(!call("get_theme", "{'an_argument_with_a_name_that_is_longer_than_the_buffer_of_the_program':1}") &&
                  has("the names of the list"),
              "a long name of an argument is an error");
    emp_check(!call("get_theme", "{}") && has("No app runs. Start the app, then try again."), "no app is an error");
    emp_check(succeeds("list_apps", "{}") && has("'text':'[]'"), "the list of the apps is empty");
}

/* --- The protocol with apps --- */

static void check_tools(void)
{
    SDL_Process *app = start_app("First", "normal");
    emp_check(succeeds("get_widget_tree", "{}") && has("'text':'3 button \\'First\\''}"),
              "the program waits for an app that starts, and finds its widgets");
    emp_check(succeeds("list_apps", "{}") && has("\\'app\\':\\'First\\'") && has("\\'state\\':\\'ready\\'"),
              "the list has the app");
    emp_check(!call("get_selected_widget", "{}") && has("'isError':true"), "an error of a tool goes to the agent");
    emp_check(succeeds("describe_widget", "{'widget':1}"), "the agent reads the styles");
    emp_check(succeeds("get_theme", "{'app':'First'}") && has("EMP_BACKGROUND"), "the agent selects the app by its name");
    emp_check(succeeds("get_screenshot", "{}") && has("},{'type':'image','data':'iVBORw0KGgo") && has("'mimeType':'image/png'}"),
              "the agent gets an image");
    emp_check(succeeds("set_style", "{'widget':1,'style':{'pad':4}}"), "the agent changes a style");
    emp_check(succeeds("create_widget", "{'parent':1,'type':'label','text':'New \\'text\\''}"), "the agent makes a widget");
    emp_check(succeeds("get_widget_tree", "{}") && has("New "), "the new widget is in the app");
    emp_check(succeeds("wait_for", "{'until':'exists','role':'label','name':'New \\'text\\''}") && has("condition_true"),
              "the agent waits for a widget");
    emp_check(succeeds("wait_for", "{'until':'gone','role':'button','milliseconds':300}") && has("time_over"),
              "the time of a wait ends while the app is idle");
    emp_check(succeeds("remove_preview", "{}"), "the agent removes the previews");
    emp_check(succeeds("get_log", "{'level':'error'}") && has("\\'messages\\':[],"), "the agent reads the log, which has no error");
    send_line("{'jsonrpc':'2.0','id':7,'method':'tools/call','params':{'name':'get_theme'}}");
    read_answer();
    emp_check(has("'id':7,'result':{'content':[{'type':'text',") && has("'isError':false"), "the old protocol also calls tools");

    emp_check(succeeds("get_theme", "{}") && has("This is the app \\'First\\', process "), "the result names the app");

    kill_app(app);
    app = start_app("First", "normal");
    emp_check(succeeds("get_theme", "{}"), "the program finds the app after a restart, although the old socket is there");

    SDL_Process *second = start_app("Second", "normal");
    bool has_both = false;
    for (int i = 0; i < 100 && !has_both; i++) {
        SDL_Delay(50);
        has_both = call("list_apps", "{}") && strstr(line, "Second") != NULL;
    }
    emp_check(!call("get_theme", "{}") && has("More than one app runs.") && has("(First)") && has("(Second)"),
              "two apps need a selection");
    emp_check(succeeds("get_widget_tree", "{'app':'Second'}") && has("Second"), "the agent selects the second app");
    char arguments[64];
    const SDL_PropertiesID properties = SDL_GetProcessProperties(second);
    (void)snprintf(arguments, sizeof(arguments), "{'app':%d}",
                   (int)SDL_GetNumberProperty(properties, SDL_PROP_PROCESS_PID_NUMBER, 0));
    emp_check(succeeds("get_widget_tree", arguments) && has("Second"), "a process number selects an app");
    emp_check(!call("get_theme", "{'app':'Third'}") && has("does not run"), "an unknown app is an error");
    kill_app(second);
    second = start_app("Second", "normal");
    emp_check(succeeds("get_theme", "{'app':'Second'}"), "the program waits for the selected app, although the first one runs");
    kill_app(second);
    kill_app(app);
}

static void check_app_failures(void)
{
    SDL_Process *app = start_app("Old", "old");
    emp_check(!call("get_theme", "{}") && has("The app has Empennage 2.0.3"), "a different version is an error");
    kill_app(app);

    app = start_app("Blocked", "blocked");
    emp_check(!call("get_theme", "{}") && has("The app does not answer"), "a blocked app is an error");
    send_line("{'jsonrpc':'2.0','id':9,'method':'tools/call','params':{'name':'get_theme'}}");
    SDL_Delay(1000);
    kill_app(app);
    read_answer();
    emp_check(has("The app ended during the call") && has("'isError':true"), "an app that ends during a call is an error");
}

int main(int argc, char **argv)
{
    const bool only_failures = argc > 1 && strcmp(argv[1], "failures") == 0;
    (void)emp_test_empty_socket_folder();
    const char *const arguments[] = {EMP_MCP_PROGRAM, NULL};
    program = SDL_CreateProcess(arguments, true);
    emp_check(program != NULL, "the program starts");
    if (program == NULL) {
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
    int exit_code = -1;
    emp_check(SDL_CloseIO(SDL_GetProcessInput(program)), "the agent closes the connection");
    emp_check(SDL_WaitProcess(program, true, &exit_code) && exit_code == 0, "the program ends without an error");
    SDL_DestroyProcess(program);
    return emp_check_exit_code();
}
