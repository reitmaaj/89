#ifndef RE89_LEXER_H
#define RE89_LEXER_H
#include "re89.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct re89_lexer re89_lexer;
/* Input and program are borrowed and must outlive the lexer.
 * Creates a minimized eager DFA and memoizes failed suffix searches.
 * Nullable rules are ignored at zero length. No priorities or skip rules.
 */
re89_lexer *re89_lexer_new(const re89_program *, const unsigned char *,
                           size_t length, size_t state_budget);
void re89_lexer_free(re89_lexer *);
/* 1 = token, 0 = end, -1 = no nonempty match at current offset.
 * No progress on error. Flags must hold pattern_count bytes. */
int re89_lexer_next(re89_lexer *, size_t *offset, size_t *length,
                    unsigned char *flags);
#ifdef __cplusplus
}
#endif
#endif
