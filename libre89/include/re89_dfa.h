#ifndef RE89_DFA_H
#define RE89_DFA_H
#include "re89.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Optional representation bridge for automata composition.
 * Initial state is zero. Transitions are total:
 * next = transition[state * classes + byte_class[byte]].
 * accepting[state * patterns + rule] is 0 or 1.
 * productive[state] means some continuation can reach acceptance.
 * All arrays are immutable and borrowed until context destruction. */
typedef struct re89_dfa_tables {
    size_t states, classes, patterns;
    const unsigned int *byte_class; /* exactly 256 entries */
    const size_t *transition;
    const unsigned char *accepting, *productive;
} re89_dfa_tables;

/* Only eager RE89_DFA contexts expose stable state identities.
 * Returns 0 on success; -1 otherwise, leaving *out unchanged. */
int re89_dfa_view(const re89_context *context, re89_dfa_tables *out);

#ifdef __cplusplus
}
#endif
#endif
