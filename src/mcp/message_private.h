/* The messages between the app and the program empennage_mcp. Each message is one JSON object in one line.
 *
 *   app      {"app": "Gallery", "version": 1000}
 *   program  {"tool": "get_theme", "arguments": {}}
 *   app      {"result": {...}, "png": "<base64>"} or {"error": "A sentence."}
 *
 * If "result" is a string, the agent gets its text. It gets each other value as JSON.
 *
 * Each connection has one call. Thus an app that starts again needs no new connection of the coding agent. */

#ifndef EMP_MCP_MESSAGE_PRIVATE_H
#define EMP_MCP_MESSAGE_PRIVATE_H

#include <emp_internal/json.h>
#include <stdbool.h>
#include <stddef.h>

enum {
    EMP_MCP_APP_NAME_SIZE = 64,
    EMP_MCP_TOOL_NAME_SIZE = 64,
    EMP_MCP_REQUEST_MAX = 256 * 1024,      /* bytes */
    EMP_MCP_ANSWER_MAX = 32 * 1024 * 1024, /* An image of 1,600 x 1,600 pixels in base64 needs 14 MB or less. */
    EMP_MCP_ANSWER_TIME = 10000,           /* milliseconds. The UI thread must complete a call in this time. */
    EMP_MCP_WAIT_TIME_MAX = 8000           /* milliseconds. A tool that waits ends before EMP_MCP_ANSWER_TIME. */
};

/* A value in a JSON text */
typedef struct emp_mcp_item {
    const char *text;
    size_t length;
    emp_json_kind_t kind;
} emp_mcp_item_t;

/* Returns true if the text is one correct JSON object. The functions below accept only such a text. */
bool emp_mcp_is_object(const char *text, size_t length);

/* Reads the next key of an object. json is then at the value. Returns false at the end of the object. If the key is longer than
 * its buffer, key is empty. */
bool emp_mcp_next_member(emp_json_t *json, char *key, size_t size);

/* Finds a value of the object. Returns false if the object does not have the key. */
bool emp_mcp_find_item(const char *text, size_t length, const char *key, emp_mcp_item_t *item);

/* Copies a string of the object. Returns false if the value is missing, is not a string or is too long. */
bool emp_mcp_find_text(const char *text, size_t length, const char *key, char *buffer, size_t size);

#endif
