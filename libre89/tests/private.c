#include "private.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Test minimality by the independent table-filling decision procedure:
 * every distinct pair must be distinguishable by some suffix. */
static void distinguishable(const re89_context *c)
{
    unsigned char *diff;
    size_t n, i, j, k, a, b;
    int change;
    n = c->used;
    diff = (unsigned char *)calloc(n * n, 1);
    assert(diff);
    for (i = 0; i < n; ++i)
        for (j = 0; j < i; ++j)
            diff[i*n+j] = diff[j*n+i] = (unsigned char)
                (memcmp(c->labels+i*c->p->count,
                        c->labels+j*c->p->count,c->p->count) != 0);
    do {
        change = 0;
        for (i = 0; i < n; ++i) {
            for (j = 0; j < i; ++j) {
                if (diff[i*n+j]) continue;
                for (k = 0; k < c->p->classes; ++k) {
                    a = c->trans[i*c->p->classes+k];
                    b = c->trans[j*c->p->classes+k];
                    if (diff[a*n+b]) {
                        diff[i*n+j] = diff[j*n+i] = 1;
                        change = 1; break;
                    }
                }
            }
        }
    } while (change);
    for (i = 0; i < n; ++i)
        for (j = 0; j < i; ++j) assert(diff[i*n+j]);
    free(diff);
}

static void reachable(const re89_context *c)
{
    unsigned char *seen;
    size_t i, j, q;
    int change;
    seen = (unsigned char *)calloc(c->used, 1);
    assert(seen); seen[0] = 1;
    do {
        change = 0;
        for (i = 0; i < c->used; ++i) {
            if (!seen[i]) continue;
            for (j = 0; j < c->p->classes; ++j) {
                q = c->trans[i*c->p->classes+j];
                assert(q < c->used);
                if (!seen[q]) { seen[q] = 1; change = 1; }
            }
        }
    } while (change);
    for (i = 0; i < c->used; ++i) assert(seen[i]);
    free(seen);
}

static re89_program *make(const char *s)
{
    re89_pattern p;
    re89_program *r;
    p.data = s; p.length = strlen(s);
    r = re89_compile(&p, 1, NULL, NULL);
    assert(r); return r;
}

static void check_dfa(const char *s, size_t states)
{
    re89_program *p;
    re89_context *c;
    p = make(s); c = re89_context_new(p, RE89_DFA, 0); assert(c);
    assert(c->used == states);
    assert(!c->sets && !c->index && !c->scratch);
    reachable(c); distinguishable(c);
    re89_context_free(c); re89_program_free(p);
}

static void eviction(void)
{
    re89_program *p;
    re89_context *c;
    unsigned char flags;
    size_t i;
    p = make("(ab)*");
    c = re89_context_new(p, RE89_ADAPTIVE, 1); assert(c);
    for (i = 0; i < 20; ++i) {
        re89_step(c, (unsigned char)(i % 2 ? 'b' : 'a'));
        re89_accept(c, &flags);
        assert(flags == (unsigned char)(i % 2));
        assert(c->used <= c->cap);
        assert(!re89_dead(c));
    }
    assert(c->fallback && c->rebuilds == 2 && c->current == NONE);
    re89_reset(c); re89_accept(c, &flags);
    assert(flags && !c->fallback);
    re89_step(c, 'x');
    assert(re89_dead(c));
    re89_context_free(c); re89_program_free(p);
}

static void all_scalars(void)
{
    re89_program *p;
    re89_context *c;
    unsigned long u;
    unsigned char b[4], flag;
    size_t n;
    p = make("."); c = re89_context_new(p, RE89_DFA, 0); assert(c);
    /* Independent UTF-8 encoding oracle: quotient/remainder arithmetic. */
    for (u = 0; u <= 0x10ffffUL; ++u) {
        if (u < 128) { n = 1; b[0] = (unsigned char)u; }
        else if (u < 2048) {
            n = 2; b[0] = (unsigned char)(192 + u / 64);
            b[1] = (unsigned char)(128 + u % 64);
        } else if (u < 65536) {
            n = 3; b[0] = (unsigned char)(224 + u / 4096);
            b[1] = (unsigned char)(128 + u / 64 % 64);
            b[2] = (unsigned char)(128 + u % 64);
        } else {
            n = 4; b[0] = (unsigned char)(240 + u / 262144);
            b[1] = (unsigned char)(128 + u / 4096 % 64);
            b[2] = (unsigned char)(128 + u / 64 % 64);
            b[3] = (unsigned char)(128 + u % 64);
        }
        re89_match(c, b, n, &flag);
        assert(flag == (unsigned char)(u < 0xd800UL || u > 0xdfffUL));
    }
    re89_context_free(c); re89_program_free(p);
}

int main(void)
{
    check_dfa("[]", 1);
    check_dfa("()", 2);
    check_dfa("a", 3);
    check_dfa("a*", 2);
    check_dfa("a{5}", 7);
    check_dfa("a{2,5}", 7);
    check_dfa("a{2,}", 4);
    check_dfa("a{,5}", 7);
    check_dfa("[]{0}", 2);
    check_dfa("[]{1,5}", 1);
    check_dfa("(){1000000}", 2);
    check_dfa("(a|b)*abb", 5);
    eviction();
    all_scalars();
    puts("private DFA and Unicode invariants passed");
    return 0;
}
