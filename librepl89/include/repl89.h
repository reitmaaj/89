#ifndef REPL89_H
#define REPL89_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

typedef struct repl89 repl89;

typedef enum repl89_status {
    REPL89_OK = 0,
    REPL89_ENOMEM = -1,
    REPL89_EIO = -2,
    REPL89_ETTY = -3,
    REPL89_EUTF8 = -4,
    REPL89_EINVAL = -5,
    REPL89_ESTATE = -6
} repl89_status;

/* Stable ASCII token, e.g. "OK" or "EINVAL"; "UNKNOWN" for any other value.
   Immutable static storage; allocation free; total. */
const char *repl89_status_name(repl89_status status);

/* Human-readable static text; wording is not part of the contract.
   Immutable static storage; allocation free; total. */
const char *repl89_status_message(repl89_status status);

typedef enum repl89_event {
    REPL89_EVENT_NONE = 0,
    REPL89_EVENT_SUBMIT,
    REPL89_EVENT_CANCEL,
    REPL89_EVENT_EOF
} repl89_event;

typedef enum repl89_result {
    REPL89_RESULT_SUBMIT = 0,
    REPL89_RESULT_CANCEL,
    REPL89_RESULT_EOF,
    REPL89_RESULT_ERROR
} repl89_result;

typedef struct repl89_text {
    const char *data;
    size_t len;
} repl89_text;

typedef struct repl89_config {
    int input_fd;
    int output_fd;
    unsigned int tab_width;
    size_t history_limit;
    const char *continuation_prompt;
} repl89_config;

repl89 *repl89_new(const repl89_config *config);
void repl89_free(repl89 *r);

repl89_status repl89_start(repl89 *r, const char *prompt);
repl89_status repl89_feed(repl89 *r, repl89_event *event);
repl89_result repl89_read(repl89 *r, const char *prompt, repl89_text *text,
                          repl89_status *error);

#ifdef __cplusplus
}
#endif

#endif
