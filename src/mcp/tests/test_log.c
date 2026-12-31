/* A coding agent reads the log of the app with get_log. */

#include "../../platform/tests/socket_folder.h"
#include "agent.h"

#include <emp_internal/log.h>
#include <empennage/empennage.h>
#include <empennage/mcp.h>
#include <empennage/testkit.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { KEPT = 200 /* messages, as docs/mcp.md says */ };

/* Returns the last answer, or an empty text after an error. */
static const char *json_text(void)
{
    const char *json = agent_answer()->json.text;
    return json != NULL ? json : "";
}

/* Returns the number of the last message, from the end of the last answer. */
static unsigned int last_number(void)
{
    static const char key[] = "\"last\":";
    const char *place = strstr(json_text(), key);
    return place != NULL ? (unsigned int)strtoul(place + strlen(key), NULL, 10) : 0U;
}

static unsigned int count_messages(void)
{
    static const char key[] = "{\"number\":";
    unsigned int count = 0;
    for (const char *place = strstr(json_text(), key); place != NULL; place = strstr(place + 1, key)) {
        count++;
    }
    return count;
}

static void check_without_server(void)
{
    emp_log(EMP_LOG_ERROR, "Before the server");
    emp_check(agent_call("get_log", "{}") && agent_has("{'messages':[],'lost':0,'last':0}"),
              "an app without the server keeps no message");
}

static void check_new_messages(void)
{
    emp_check(agent_call("get_log", "{}") && agent_has("'level':'info','text':'The MCP server runs.") && count_messages() == 1U,
              "the first message is that of the server, and the message before it is not there");
    emp_check(emp_button_create(NULL, NULL) == NULL, "a wrong call of the app fails");
    emp_check(agent_call("get_log", "{'after':1}") && agent_has("[{'number':2,'level':'error','text':'A button needs a parent") &&
                  count_messages() == 1U && last_number() == 2U,
              "the agent sees the reason of a wrong call, and only the new message");
    emp_check(agent_call("get_log", "{'after':2}") && agent_has("{'messages':[],'lost':0,'last':2}"), "no message is new");
    emp_log(EMP_LOG_WARNING, "A \"new\" message");
    emp_check(agent_call("get_log", "{'after':2}") && agent_has("[{'number':3,'level':'warning','text':'A \\'new\\' message'}]"),
              "the next call returns the next message");
}

static void check_levels(void)
{
    emp_check(agent_call("get_log", "{'level':'error'}") && count_messages() == 1U && agent_has("'number':2,'level':'error'") &&
                  last_number() == 3U,
              "the agent asks only for errors");
    emp_check(agent_call("get_log", "{'level':'warning'}") && count_messages() == 2U && agent_has("'number':3,'level':'warning'"),
              "the agent asks for errors and warnings");
    emp_check(!agent_call("get_log", "{'level':'loud'}") && agent_has_error("error or warning"), "an unknown level is an error");
    emp_check(!agent_call("get_log", "{'level':'a level with a very long name'}") && agent_has_error("longer than"),
              "a long level is an error");
}

/* The agent keeps its number while the developer starts the app again. The numbers then start at 1. */
static void check_strange_numbers(void)
{
    emp_check(agent_call("get_log", "{'after':1000}") && count_messages() == 3U, "a number of an earlier app returns all messages");
    emp_check(agent_call("get_log", "{'after':-5}") && count_messages() == 3U && agent_has("'lost':0"),
              "a negative number returns all messages");
    emp_check(agent_call("get_log", "{'after':1e300}") && count_messages() == 3U, "a very large number returns all messages");
}

static void check_private_text(void)
{
    lv_obj_t *input = emp_text_input_create(emp_test_screen(), &(emp_text_input_desc_t){.accessible_name = "Code"});
    emp_check(input != NULL && emp_test_run(0) == EMP_OK && emp_test_click(input) == EMP_OK &&
                  emp_test_text("hunter2") == EMP_OK && strcmp(emp_text_input_text(input), "hunter2") == 0,
              "the user types a text");
    emp_check(agent_call("get_log", "{}") && strstr(json_text(), "hunter2") == NULL,
              "the log does not have the text that the user typed");
}

static void check_limit(void)
{
    emp_check(agent_call("get_log", "{}"), "the agent reads the log");
    const unsigned int before = last_number();
    const uint64_t allocations = emp_test_allocation_count();
    for (int i = 1; i <= KEPT + 50; i++) {
        emp_log(EMP_LOG_INFO, "Message %d.", i);
    }
    emp_check(emp_test_allocation_count() == allocations, "the messages need no new memory");
    emp_check(agent_call("get_log", "{'after':%u}", before) && count_messages() == (unsigned int)KEPT && agent_has("'lost':50,") &&
                  agent_has("'text':'Message 51.'") && agent_has("'text':'Message 250.'"),
              "the app keeps the last 200 messages, and the agent knows the number of the lost ones");
    emp_check(strstr(json_text(), "Message 50.") == NULL, "the oldest messages are not there");

    char text[EMP_LOG_MESSAGE_MAX];
    (void)memset(text, '\x01', sizeof(text) - 1U); /* JSON needs 6 bytes for this character. */
    text[sizeof(text) - 1U] = '\0';
    for (int i = 0; i < KEPT; i++) {
        emp_log(EMP_LOG_INFO, "%s", text);
    }
    emp_check(agent_call("get_log", "{}") && count_messages() == (unsigned int)KEPT, "the longest log fits in an answer");
}

static void check_second_server(void)
{
    const unsigned int last = last_number();
    emp_check(emp_mcp_stop() == EMP_OK, "the server stops");
    emp_log(EMP_LOG_ERROR, "Between two servers");
    emp_check(agent_call("get_log", "{}") && count_messages() == 0U, "the messages end with the server");
    emp_check(emp_mcp_start("Test") == EMP_OK, "the server starts again");
    emp_check(agent_call("get_log", "{'after':%u}", last) && count_messages() == 1U && last_number() == last + 1U,
              "the numbers continue in the same app");
}

int main(void)
{
    (void)emp_test_empty_socket_folder();
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_without_server();
    emp_check(emp_mcp_start("Test") == EMP_OK, "the server starts");
    check_new_messages();
    check_levels();
    check_strange_numbers();
    check_private_text();
    check_limit();
    check_second_server();
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
