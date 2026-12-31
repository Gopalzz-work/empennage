/* The program empennage_mcp. A coding agent starts it and speaks the Model Context Protocol (MCP) with it: one JSON-RPC message
 * in each line of stdin and stdout. The program gives each tool call to a running app.
 *
 * It supports the version 2026-07-28, in which each request names its version, and the version 2025-11-25, which starts with
 * the request "initialize". Both have the same requests for tools. Thus the program needs no state. */

#include "program_private.h"

#include "tools_private.h"

#include <emp_internal/memory.h>
#include <empennage/version.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

#define NEW_VERSION "2026-07-28"
#define OLD_VERSION "2025-11-25"
#define VERSION_KEY "io.modelcontextprotocol/protocolVersion"
#define CAPABILITIES_KEY "io.modelcontextprotocol/clientCapabilities"

#define TEXT_OF(value) #value
#define VERSION_TEXT(major, minor, patch) TEXT_OF(major) "." TEXT_OF(minor) "." TEXT_OF(patch)

enum {
    METHOD_SIZE = 64,
    VERSION_SIZE = 32,
    LIST_TIME = 60000, /* milliseconds. The agent can keep the list of the tools for this time. */

    /* The error codes of JSON-RPC and MCP */
    ERROR_PARSE = -32700,
    ERROR_REQUEST = -32600,
    ERROR_METHOD = -32601,
    ERROR_ARGUMENTS = -32602,
    ERROR_VERSION = -32022
};

static const char instructions[] =
    "Empennage is a UI framework for C. These tools show and change an app that runs now. Changes are previews: they do not "
    "change the source code, and they end with the app. To keep a change, write it in the C code with the same field names and "
    "token names, build the app and start it again. The tools click, press_key, type_text and scroll are not previews: they "
    "start the real actions of the app, for example a delete.";

typedef struct request {
    emp_mcp_item_t id;
    emp_mcp_item_t parameters; /* an object. Its text is NULL if the request has none. */
    char method[METHOD_SIZE];
    char version[VERSION_SIZE]; /* the version that the request names, or an empty text for the old version */
    emp_json_writer_t json;     /* the answer */
} request_t;

/* --- The parts of an answer --- */

static void write_member(emp_json_writer_t *json, const char *key, const char *text)
{
    emp_json_write_key(json, key);
    emp_json_write_text(json, text);
}

static void start_answer(request_t *request)
{
    emp_json_write_object(&request->json);
    write_member(&request->json, "jsonrpc", "2.0");
    emp_json_write_key(&request->json, "id");
    if (request->id.text != NULL) {
        emp_json_write_value(&request->json, request->id.text, request->id.length);
    } else {
        emp_json_write_null(&request->json);
    }
}

static void write_error(request_t *request, int code, const char *message)
{
    emp_json_writer_t *json = &request->json;
    start_answer(request);
    emp_json_write_key(json, "error");
    emp_json_write_object(json);
    emp_json_write_key(json, "code");
    emp_json_write_number(json, code);
    write_member(json, "message", message);
    if (code == ERROR_VERSION) {
        emp_json_write_key(json, "data");
        emp_json_write_object(json);
        emp_json_write_key(json, "supported");
        emp_json_write_array(json);
        emp_json_write_text(json, NEW_VERSION);
        emp_json_write_array_end(json);
        write_member(json, "requested", request->version);
        emp_json_write_object_end(json);
    }
    emp_json_write_object_end(json);
    emp_json_write_object_end(json);
}

static void write_server(emp_json_writer_t *json, const char *key)
{
    emp_json_write_key(json, key);
    emp_json_write_object(json);
    write_member(json, "name", "empennage");
    write_member(json, "version", VERSION_TEXT(EMP_VERSION_MAJOR, EMP_VERSION_MINOR, EMP_VERSION_PATCH));
    emp_json_write_object_end(json);
}

static void start_result(request_t *request)
{
    emp_json_writer_t *json = &request->json;
    start_answer(request);
    emp_json_write_key(json, "result");
    emp_json_write_object(json);
    if (request->version[0] != '\0') {
        write_member(json, "resultType", "complete");
        emp_json_write_key(json, "_meta");
        emp_json_write_object(json);
        write_server(json, "io.modelcontextprotocol/serverInfo");
        emp_json_write_object_end(json);
    }
}

static void end_result(request_t *request)
{
    emp_json_write_object_end(&request->json);
    emp_json_write_object_end(&request->json);
}

/* The agent can keep this result. */
static void write_cache_time(request_t *request)
{
    if (request->version[0] != '\0') {
        emp_json_write_key(&request->json, "ttlMs");
        emp_json_write_number(&request->json, LIST_TIME);
        write_member(&request->json, "cacheScope", "public");
    }
}

static void write_capabilities(emp_json_writer_t *json)
{
    emp_json_write_key(json, "capabilities");
    emp_json_write_object(json);
    emp_json_write_key(json, "tools");
    emp_json_write_object(json);
    emp_json_write_object_end(json);
    emp_json_write_object_end(json);
}

/* --- Start --- */

/* The old version */
static void answer_initialize(request_t *request)
{
    emp_json_writer_t *json = &request->json;
    request->version[0] = '\0';
    start_result(request);
    write_member(json, "protocolVersion", OLD_VERSION);
    write_capabilities(json);
    write_server(json, "serverInfo");
    write_member(json, "instructions", instructions);
    end_result(request);
}

static void answer_ping(request_t *request)
{
    start_result(request);
    end_result(request);
}

/* The new version */
static void answer_discover(request_t *request)
{
    emp_json_writer_t *json = &request->json;
    start_result(request);
    emp_json_write_key(json, "supportedVersions");
    emp_json_write_array(json);
    emp_json_write_text(json, NEW_VERSION);
    emp_json_write_array_end(json);
    write_capabilities(json);
    write_member(json, "instructions", instructions);
    write_cache_time(request);
    end_result(request);
}

/* --- Tools --- */

static void answer_list(request_t *request)
{
    start_result(request);
    emp_json_write_key(&request->json, "tools");
    emp_mcp_write_tools(&request->json);
    write_cache_time(request);
    end_result(request);
}

static void write_text(emp_json_writer_t *json, const char *text)
{
    emp_json_write_object(json);
    write_member(json, "type", "text");
    write_member(json, "text", text);
    emp_json_write_object_end(json);
}

/* Writes the result of a tool. image is a JSON string with base64, or NULL. note is a second text, or NULL. */
static void write_tool_result(request_t *request, const char *text, const emp_mcp_item_t *image, const char *note,
                              bool is_error)
{
    emp_json_writer_t *json = &request->json;
    start_result(request);
    emp_json_write_key(json, "content");
    emp_json_write_array(json);
    write_text(json, text);
    if (note != NULL) {
        write_text(json, note);
    }
    if (image != NULL) {
        emp_json_write_object(json);
        write_member(json, "type", "image");
        emp_json_write_key(json, "data");
        emp_json_write_value(json, image->text, image->length);
        write_member(json, "mimeType", "image/png");
        emp_json_write_object_end(json);
    }
    emp_json_write_array_end(json);
    emp_json_write_key(json, "isError");
    emp_json_write_bool(json, is_error);
    end_result(request);
}

/* The agent gets a string without its JSON form, and each other value as JSON. The caller releases the text with emp_free. Returns
 * NULL if there is no memory. */
static char *copy_result(const emp_mcp_reply_t *reply, const emp_mcp_item_t *result)
{
    char *text = emp_alloc(result->length + 1U);
    if (text == NULL) {
        return NULL;
    }
    if (result->kind == EMP_JSON_STRING) { /* The text is not longer than its JSON form. */
        (void)emp_mcp_find_text(reply->text, reply->length, "result", text, result->length + 1U);
    } else {
        (void)memcpy(text, result->text, result->length);
        text[result->length] = '\0';
    }
    return text;
}

/* If the agent did not select an app, the result names the app. It can be a different one than before. */
static void write_reply(request_t *request, emp_mcp_reply_t *reply, bool is_selected)
{
    emp_mcp_item_t result;
    emp_mcp_item_t image;
    if (reply->error[0] == '\0' && emp_mcp_find_item(reply->text, reply->length, "result", &result)) {
        const bool has_image = emp_mcp_find_item(reply->text, reply->length, "png", &image);
        char *text = copy_result(reply, &result);
        if (text == NULL) {
            write_tool_result(request, "There is no memory for the result.", NULL, NULL, true);
            return;
        }
        char note[EMP_MCP_APP_NAME_SIZE + 64];
        (void)snprintf(note, sizeof(note), "This is the app \"%s\", process %u.", reply->app.name,
                       (unsigned int)reply->app.process);
        write_tool_result(request, text, has_image ? &image : NULL, is_selected ? NULL : note, false);
        emp_free(text);
        return;
    }
    if (reply->error[0] == '\0' &&
        !emp_mcp_find_text(reply->text, reply->length, "error", reply->error, sizeof(reply->error))) {
        (void)snprintf(reply->error, sizeof(reply->error), "The answer of the app is not correct.");
    }
    write_tool_result(request, reply->error, NULL, NULL, true);
}

static void answer_apps(request_t *request)
{
    static const char *const states[] = {
        [EMP_MCP_APP_READY] = "ready",
        [EMP_MCP_APP_BUSY] = "does not answer",
        [EMP_MCP_APP_OTHER_VERSION] = "has a different version of Empennage",
    };
    emp_mcp_app_t apps[EMP_LOCAL_SERVERS_MAX];
    const size_t count = emp_mcp_find_apps("", apps);
    emp_json_writer_t list = emp_json_writer_open(EMP_MCP_REQUEST_MAX);
    emp_json_write_array(&list);
    for (size_t i = 0; i < count; i++) {
        emp_json_write_object(&list);
        write_member(&list, "app", apps[i].name);
        emp_json_write_key(&list, "process");
        emp_json_write_number(&list, apps[i].process);
        write_member(&list, "state", states[apps[i].state]);
        emp_json_write_object_end(&list);
    }
    emp_json_write_array_end(&list);
    if (emp_json_writer_result(&list) == EMP_OK) {
        write_tool_result(request, list.text, NULL, NULL, false);
    } else {
        write_tool_result(request, "There is no memory for the list.", NULL, NULL, true);
    }
    emp_free(list.text);
}

/* Copies all arguments except "app". An agent can also write the process number as a number. */
static bool split_arguments(const emp_mcp_item_t *arguments, emp_json_writer_t *others, char *app, size_t size)
{
    emp_json_failure_t failure = {.result = EMP_OK};
    emp_json_t json = emp_json_open(arguments->text, arguments->length, 0, &failure);
    char key[EMP_MCP_TOOL_NAME_SIZE];
    app[0] = '\0';
    emp_json_write_object(others);
    bool is_correct = emp_json_next(&json);
    while (is_correct && emp_mcp_next_member(&json, key, sizeof(key))) {
        const size_t start = json.start;
        const emp_json_kind_t kind = json.kind;
        is_correct = emp_json_finish(&json) && key[0] != '\0'; /* A name that is too long is empty here. */
        const size_t length = json.at - start;
        if (strcmp(key, emp_mcp_app_argument) != 0) {
            emp_json_write_key(others, key);
            emp_json_write_value(others, arguments->text + start, length);
        } else if (kind == EMP_JSON_STRING) {
            is_correct = is_correct && emp_json_copy_text(&json, start, app, size);
        } else {
            is_correct = is_correct && kind == EMP_JSON_NUMBER && length < size;
            if (is_correct) {
                (void)memcpy(app, arguments->text + start, length);
                app[length] = '\0';
            }
        }
    }
    emp_json_write_object_end(others);
    return is_correct && emp_json_writer_result(others) == EMP_OK;
}

static void answer_call(request_t *request)
{
    const emp_mcp_item_t *parameters = &request->parameters;
    char tool[EMP_MCP_TOOL_NAME_SIZE] = "";
    if (parameters->text == NULL || !emp_mcp_find_text(parameters->text, parameters->length, "name", tool, sizeof(tool)) ||
        (strcmp(tool, emp_mcp_list_apps) != 0 && emp_mcp_find_tool(tool) == NULL)) {
        write_error(request, ERROR_ARGUMENTS, "Unknown tool");
        return;
    }
    if (strcmp(tool, emp_mcp_list_apps) == 0) {
        answer_apps(request);
        return;
    }
    emp_mcp_item_t arguments = {.text = "{}", .length = 2, .kind = EMP_JSON_OBJECT};
    (void)emp_mcp_find_item(parameters->text, parameters->length, "arguments", &arguments); /* It can be missing. */
    emp_json_writer_t others = emp_json_writer_open(EMP_MCP_REQUEST_MAX);
    char app[EMP_MCP_APP_NAME_SIZE];
    if (arguments.kind != EMP_JSON_OBJECT || !split_arguments(&arguments, &others, app, sizeof(app))) {
        write_tool_result(request,
                          "The arguments must be one object with the names of the list of tools, and \"app\" must be a name or a "
                          "process number.",
                          NULL, NULL, true);
    } else {
        emp_mcp_reply_t reply;
        const emp_mcp_item_t rest = {.text = others.text, .length = others.length, .kind = EMP_JSON_OBJECT};
        emp_mcp_call_app(app, tool, &rest, &reply);
        write_reply(request, &reply, app[0] != '\0');
        emp_free(reply.text);
    }
    emp_free(others.text);
}

/* --- Messages --- */

typedef enum method_versions { BOTH, OLD_ONLY, NEW_ONLY } method_versions_t;

typedef struct method {
    const char *name;
    void (*answer)(request_t *request);
    method_versions_t versions;
} method_t;

static const method_t methods[] = {
    {"server/discover", answer_discover, NEW_ONLY},
    {"ping", answer_ping, OLD_ONLY},
    {"tools/list", answer_list, BOTH},
    {"tools/call", answer_call, BOTH},
};

/* Reads the version that a request of the new protocol names. Returns false if such a request is not complete. */
static bool read_version(request_t *request)
{
    emp_mcp_item_t meta;
    emp_mcp_item_t capabilities;
    if (request->parameters.text != NULL &&
        emp_mcp_find_item(request->parameters.text, request->parameters.length, "_meta", &meta) &&
        meta.kind == EMP_JSON_OBJECT) {
        const bool has_version =
            emp_mcp_find_text(meta.text, meta.length, VERSION_KEY, request->version, sizeof(request->version));
        return !has_version || strcmp(request->version, NEW_VERSION) != 0 ||
               emp_mcp_find_item(meta.text, meta.length, CAPABILITIES_KEY, &capabilities);
    }
    return true;
}

static void answer_request(request_t *request)
{
    if (strcmp(request->method, "initialize") == 0) {
        answer_initialize(request);
        return;
    }
    if (!read_version(request)) {
        write_error(request, ERROR_ARGUMENTS, "The request has no " CAPABILITIES_KEY ".");
        return;
    }
    const bool is_new = request->version[0] != '\0';
    if (is_new && strcmp(request->version, NEW_VERSION) != 0) {
        write_error(request, ERROR_VERSION, "Unsupported protocol version");
        return;
    }
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); i++) {
        const bool has_method = methods[i].versions == BOTH || (methods[i].versions == NEW_ONLY) == is_new;
        if (has_method && strcmp(request->method, methods[i].name) == 0) {
            methods[i].answer(request);
            return;
        }
    }
    write_error(request, ERROR_METHOD, "Method not found");
}

/* Writes an answer to request->json. A notification gets no answer. */
static void handle_message(const char *text, size_t length, request_t *request)
{
    if (!emp_mcp_is_object(text, length)) {
        write_error(request, ERROR_PARSE, "The message is not one JSON object.");
        return;
    }
    emp_mcp_item_t id;
    const bool has_id = emp_mcp_find_item(text, length, "id", &id);
    const bool has_method = emp_mcp_find_text(text, length, "method", request->method, sizeof(request->method));
    if (!has_id && has_method) {
        return;
    }
    if (!has_id || !has_method || (id.kind != EMP_JSON_STRING && id.kind != EMP_JSON_NUMBER)) {
        write_error(request, ERROR_REQUEST, "The message is not a request.");
        return;
    }
    request->id = id;
    emp_mcp_item_t parameters;
    if (emp_mcp_find_item(text, length, "params", &parameters)) {
        if (parameters.kind != EMP_JSON_OBJECT) {
            write_error(request, ERROR_ARGUMENTS, "The parameters are not an object.");
            return;
        }
        request->parameters = parameters;
    }
    answer_request(request);
}

/* Reads one line without its end. Returns false at the end of stdin. The rest of a line that is too long is lost, and length is
 * then larger than the buffer. */
static bool read_line(char *line, size_t size, size_t *length)
{
    *length = 0;
    int character = getc(stdin);
    if (character == EOF) {
        return false;
    }
    while (character != EOF && character != '\n') {
        if (*length < size) {
            line[*length] = (char)character;
        }
        *length += *length <= size ? 1U : 0U;
        character = getc(stdin);
    }
    return true;
}

/* Returns false if the agent does not read stdout any more. */
static bool write_answer(const emp_json_writer_t *json)
{
    if (json->text == NULL) {
        return true; /* a notification */
    }
    if (emp_json_writer_result(json) != EMP_OK) {
        (void)fprintf(stderr, "empennage_mcp: There is no memory for an answer.\n");
        return false;
    }
    return fwrite(json->text, 1, json->length, stdout) == json->length && putc('\n', stdout) != EOF && fflush(stdout) == 0;
}

int main(void)
{
#if defined(_WIN32)
    /* A line end is one byte. If the call fails, "\r\n" is also correct for a JSON reader. */
    (void)_setmode(_fileno(stdin), _O_BINARY);
    (void)_setmode(_fileno(stdout), _O_BINARY);
#endif
    char *line = emp_alloc(EMP_MCP_REQUEST_MAX);
    if (line == NULL) {
        (void)fprintf(stderr, "empennage_mcp: There is no memory.\n");
        return EXIT_FAILURE;
    }
    size_t length = 0;
    bool is_open = true;
    /* The loop has no limit (docs/code-rules.md). The agent closes stdin to end the program. */
    while (is_open && read_line(line, EMP_MCP_REQUEST_MAX, &length)) {
        request_t request = {.json = emp_json_writer_open(EMP_MCP_ANSWER_MAX)};
        if (length > EMP_MCP_REQUEST_MAX) {
            write_error(&request, ERROR_REQUEST, "The message is too long.");
        } else {
            handle_message(line, length, &request);
        }
        is_open = write_answer(&request.json);
        emp_free(request.json.text);
    }
    emp_free(line);
    return is_open ? EXIT_SUCCESS : EXIT_FAILURE;
}
