/* Scannerless composition: reinterpret a productive byte DFA as one
 * Extended LL(1) network. The parser sees byte equivalence classes,
 * not tokens; a UTF-8 scalar can span multiple transitions. */
#include "re89.h"
#include "re89_dfa.h"
#include <ell189.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static ell189_program *network(const re89_dfa_tables *d)
{
    size_t *map, entry, n, edges, i, j, q, src, dst;
    ell189_state *s;
    ell189_edge *e;
    ell189_grammar *g;
    ell189_program *p;
    int initial_incoming;
    assert(d->patterns == 1 && d->productive[0]);
    /* Clone the initial state into a new entry, which cannot have
     * incoming edges in libell189. Keep its original only if needed. */
    initial_incoming = 0;
    for (i = 0; i < d->states; ++i)
        if (d->productive[i])
            for (j = 0; j < d->classes; ++j)
                if (!d->transition[i*d->classes+j]) initial_incoming = 1;
    map = (size_t *)calloc(d->states, sizeof(*map));
    s = (ell189_state *)calloc(d->states+1, sizeof(*s));
    e = (ell189_edge *)calloc((d->states+1)*d->classes, sizeof(*e));
    assert(map && s && e);
    n = 1; entry = 0; s[0].accepting = d->accepting[0];
    for (i = 0; i < d->states; ++i) {
        if (!d->productive[i] || (!i && !initial_incoming)) continue;
        map[i] = n;
        s[n++].accepting = d->accepting[i];
    }
    edges = 0;
    for (i = 0; i <= d->states; ++i) {
        q = i ? i-1 : 0;
        if (i && !map[q]) continue;
        src = i ? map[q] : 0;
        for (j = 0; j < d->classes; ++j) {
            dst = d->transition[q*d->classes+j];
            if (!d->productive[dst]) continue;
            assert(map[dst]);
            e[edges].source = src; e[edges].destination = map[dst];
            e[edges].kind = ELL189_TERMINAL; e[edges++].symbol = j;
        }
    }
    assert(ell189_grammar_new(d->classes,0,&entry,1,s,n,e,edges,&g)
           == ELL189_OK);
    assert(ell189_compile(g,0,&p,NULL) == ELL189_OK);
    ell189_grammar_free(g); free(map); free(s); free(e);
    return p;
}

static int recognize(ell189_parser *p, const re89_dfa_tables *d,
                     const unsigned char *s, size_t n)
{
    size_t i;
    ell189_status rc;
    ell189_event ev;
    ell189_parser_reset(p);
    for (i = 0; i < n; ++i) {
        do {
            rc = ell189_parser_step(p,d->byte_class[s[i]],&ev);
            if (rc != ELL189_OK) return 0;
        } while (ev.kind != ELL189_MATCH);
    }
    do { rc = ell189_parser_step(p,d->classes,&ev); } while (rc == ELL189_OK);
    return rc == ELL189_END;
}

int main(void)
{
    static const char *const inputs[] = {"","abb","aabb","babb","aba","xabb","abbb"};
    re89_pattern pattern;
    re89_program *r;
    re89_context *c;
    re89_dfa_tables d;
    ell189_program *p;
    ell189_parser *parser;
    unsigned char flag;
    const unsigned char *s;
    size_t i, n;
    pattern.data = "(a|b)*abb"; pattern.length = strlen(pattern.data);
    r = re89_compile(&pattern,1,NULL,NULL); assert(r);
    c = re89_context_new(r,RE89_DFA,0); assert(c);
    assert(re89_dfa_view(c,&d) == 0);
    p = network(&d);
    assert(ell189_parser_new(p,0,&parser) == ELL189_OK);
    for (i = 0; i < sizeof(inputs)/sizeof(inputs[0]); ++i) {
        s = (const unsigned char *)inputs[i]; n = strlen(inputs[i]);
        re89_match(c,s,n,&flag);
        assert(recognize(parser,&d,s,n) == !!flag);
    }
    ell189_parser_free(parser); ell189_program_free(p);
    re89_context_free(c); re89_program_free(r);
    puts("libell189 scannerless DFA integration passed");
    return 0;
}
