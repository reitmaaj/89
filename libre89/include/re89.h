#ifndef RE89_H
#define RE89_H
#include <stddef.h>
#include <stdio.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct re89_program re89_program;
typedef struct re89_context re89_context;
typedef struct {
    const char *data;
    size_t length;
} re89_pattern;
typedef struct {
    size_t pattern;
    size_t offset;
    const char *message;
} re89_error;
typedef enum {
    RE89_NFA, RE89_ADAPTIVE, RE89_DFA
} re89_strategy;
typedef enum {
    RE89_TABLE, RE89_DIRECT
} re89_backend;
typedef struct {
    size_t max_nfa_states;
    size_t max_dfa_states;
    size_t max_depth;
} re89_limits;

/* NULL limits select defaults. Input patterns and program are independent. */
re89_program *re89_compile(const re89_pattern *, size_t,
                           const re89_limits *, re89_error *);
void re89_program_free(re89_program *);
size_t re89_pattern_count(const re89_program *);

/* Program must outlive context. Cache/state budget applies per context.
 * No allocation during recognition after successful context creation.
 * Eager DFA creation fails if the state budget is insufficient.
 */
re89_context *re89_context_new(const re89_program *, re89_strategy,
                               size_t state_budget);
void re89_context_free(re89_context *);
void re89_reset(re89_context *);
void re89_step(re89_context *, unsigned char);
int re89_dead(const re89_context *);
/* Exactly pattern_count bytes, each 0 or 1. */
void re89_accept(const re89_context *, unsigned char *);
void re89_match(re89_context *, const unsigned char *, size_t,
                unsigned char *);
/* Return 1 if a prefix matches (including epsilon), else 0.
 * On failure consumed=0 and all flags=0. */
int re89_prefix(re89_context *, const unsigned char *, size_t,
                size_t *consumed, unsigned char *);

/* Emit standalone C89, with prefix_match and prefix_prefix functions.
 * Returns 0 on success; -1 on invalid name, limit, allocation or I/O error.
 * Output may be partial on I/O failure. */
int re89_emit_c(const re89_program *, FILE *, const char *prefix,
               re89_backend, size_t state_budget);
#ifdef __cplusplus
}
#endif
#endif
