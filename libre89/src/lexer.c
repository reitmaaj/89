#include "private.h"
#include "re89.h"
#include "re89_lexer.h"
#include <stdlib.h>
#include <string.h>

struct re89_lexer {
    re89_context *dfa;
    const unsigned char *input;
    size_t n, pos;
    unsigned char *hopeless;
    size_t *path;
};

re89_lexer *re89_lexer_new(const re89_program *p, const unsigned char *input,
                           size_t length, size_t budget)
{
    re89_lexer *l;
    if ((!input && length) || length == NONE) return NULL;
    l = (re89_lexer *)calloc(1, sizeof(*l));
    if (!l) return NULL;
    l->dfa = re89_context_new(p, RE89_DFA, budget);
    if (!l->dfa || !l->dfa->used || length + 1 > NONE / l->dfa->used) {
        re89_lexer_free(l); return NULL;
    }
    l->input = input; l->n = length;
    l->hopeless = (unsigned char *)re89_priv_array((length + 1) * l->dfa->used, 1);
    l->path = (size_t *)re89_priv_array(length + 1, sizeof(*l->path));
    if (!l->hopeless || !l->path) { re89_lexer_free(l); return NULL; }
    return l;
}

void re89_lexer_free(re89_lexer *l)
{
    if (!l) return;
    re89_context_free(l->dfa);
    free(l->hopeless); free(l->path); free(l);
}

/* Reps-style memoization: only states after the last accepted nonempty
 * prefix are known not to lead to any later acceptance on this input.
 * Each such (position,state) pair can terminate at most one new scan. */
int re89_lexer_next(re89_lexer *l, size_t *offset, size_t *length,
                    unsigned char *flags)
{
    size_t i, q, best, bestq, j, nq;
    const re89_context *c;
    const re89_program *p;
    c = l->dfa; p = c->p; nq = c->used;
    *offset = l->pos; *length = 0;
    memset(flags, 0, p->count);
    if (l->pos == l->n) return 0;
    i = l->pos; q = 0; best = i; bestq = 0;
    for (;;) {
        l->path[i] = q;
        if (i > l->pos && re89_priv_state_accepts(c, q)) {
            best = i; bestq = q;
        }
        if (i == l->n || !c->live[q] || l->hopeless[i * nq + q]) break;
        q = c->trans[q * p->classes + p->cls[l->input[i]]];
        ++i;
    }
    /* Exclude the accepting configuration at best; also exclude the
     * initial configuration if nullable rules accept epsilon there. */
    for (j = best + 1; j <= i; ++j)
        l->hopeless[j * nq + l->path[j]] = 1;
    if (best == l->pos) return -1;
    *length = best - l->pos;
    l->pos = best;
    memcpy(flags, c->labels + bestq * p->count, p->count);
    return 1;
}
