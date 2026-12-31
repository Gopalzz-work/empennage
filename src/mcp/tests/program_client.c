#include "program_client.h"

#include <empennage/testkit.h>

#include <SDL3/SDL_process.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_timer.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum {
    LINE_SIZE = 1024 * 1024,
    TEXT_SIZE = 2048,
    ANSWER_TIME = 30000 /* milliseconds */
};

static SDL_Process *program;
static char line[LINE_SIZE]; /* the last answer */

/* --- The connection to the program --- */

static void replace_quotes(char *text)
{
    for (char *quote = strchr(text, '\''); quote != NULL; quote = strchr(quote, '\'')) {
        *quote = '"';
    }
}

void mcp_send_text(const char *text, size_t length)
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

void mcp_send(const char *message)
{
    char text[TEXT_SIZE];
    (void)SDL_strlcpy(text, message, sizeof(text) - 1U);
    replace_quotes(text);
    const size_t length = strlen(text);
    text[length] = '\n';
    mcp_send_text(text, length + 1U);
}

void mcp_read(void)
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

bool mcp_has(const char *text)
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

bool mcp_call(const char *tool, const char *arguments)
{
    char text[TEXT_SIZE];
    (void)snprintf(text, sizeof(text),
                   "{'jsonrpc':'2.0','id':'c','method':'tools/call','params':{" NEW_META ",'name':'%s','arguments':%s}}", tool,
                   arguments);
    mcp_send(text);
    mcp_read();
    emp_check(mcp_has("{'jsonrpc':'2.0','id':'c','result':{'resultType':'complete',") &&
                  mcp_has("'content':[{'type':'text','text':'"),
              "the tool has a result");
    return strstr(line, "\"isError\":false") != NULL;
}

bool mcp_call_old(const char *tool, const char *arguments)
{
    char text[TEXT_SIZE];
    (void)snprintf(text, sizeof(text),
                   "{'jsonrpc':'2.0','id':'o','method':'tools/call','params':{'name':'%s','arguments':%s}}", tool, arguments);
    mcp_send(text);
    mcp_read();
    emp_check(mcp_has("{'jsonrpc':'2.0','id':'o','result':{'content':[{'type':'text','text':'"), "the tool has a result");
    return strstr(line, "\"isError\":false") != NULL;
}

bool mcp_succeeds(const char *tool, const char *arguments)
{
    return mcp_call(tool, arguments) || mcp_has("'isError':false");
}

const char *mcp_answer(void)
{
    return line;
}

/* --- Start and stop --- */

bool mcp_open(const char *path)
{
    const char *const arguments[] = {path, NULL};
    program = SDL_CreateProcess(arguments, true);
    emp_check(program != NULL, "the program starts");
    return program != NULL;
}

void mcp_close(void)
{
    int exit_code = -1;
    emp_check(SDL_CloseIO(SDL_GetProcessInput(program)), "the agent closes the connection");
    emp_check(SDL_WaitProcess(program, true, &exit_code) && exit_code == 0, "the program ends without an error");
    SDL_DestroyProcess(program);
    program = NULL;
}
