/* What a coding agent does in a test: it calls tools and reads the answers. */

#ifndef EMP_MCP_TEST_AGENT_H
#define EMP_MCP_TEST_AGENT_H

#include <emp_internal/log.h>
#include <emp_internal/mcp_call.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

/* Calls a tool. The arguments have the format of printf, with ' in place of ". Returns true if the tool succeeded. */
bool agent_call(const char *tool, const char *format, ...) EMP_PRINTF_ARGUMENTS;

/* If the last call waits, runs the app for this time or until the call has its answer. Returns true if the tool succeeded. */
bool agent_wait(uint32_t milliseconds);

/* The last answer. It is valid until the next call. */
const emp_mcp_answer_t *agent_answer(void);

/* Returns true if the last call failed and its error contains this text. Otherwise it prints the answer. */
bool agent_has_error(const char *text);

/* Returns true if the JSON of the last answer contains this text, with ' in place of ". Otherwise it prints the answer. */
bool agent_has(const char *text);

/* If the last answer is a JSON string, returns its text, for example the short widget tree. Otherwise it returns an empty text.
 * It is valid until the next call of this function. */
const char *agent_text(void);

/* Returns the number of the widget in the full tree that comes directly before this text, for example "'text':'Save'". Returns 0
 * if there is none. */
uint32_t agent_find(const char *text);

/* Returns the first number of a widget in the last answer. */
uint32_t agent_widget(void);

/* Releases the last answer. */
void agent_end(void);

/* The pixels of the first window. */
typedef struct frame {
    uint8_t *pixels;
    size_t size;
} frame_t;

frame_t frame_take(void);
bool frame_is_equal(const frame_t *first, const frame_t *second);
void frame_release(frame_t *frame);

#endif
