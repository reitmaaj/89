#include "direct.h"
#include "re89.h"
#include "re89_lexer.h"
#include "table.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COUNT 7
static const char *const source[COUNT] = {
    "if", "[a-z]+", "[0-9]+", "()", "[]", "[\\u03b1-\\u03c9]+", "."
};

static re89_program *compile(const char *const *v, size_t n)
{
    re89_pattern *p;
    re89_program *r;
    re89_error e;
    size_t i;
    p = (re89_pattern *)malloc(n * sizeof(*p));
    assert(p);
    for (i = 0; i < n; ++i) {
        p[i].data = v[i]; p[i].length = strlen(v[i]);
    }
    r = re89_compile(p, n, NULL, &e);
    if (!r) fprintf(stderr, "%lu:%lu: %s\n", (unsigned long)e.pattern,
                    (unsigned long)e.offset, e.message);
    free(p);
    assert(r);
    return r;
}

static void oracle_ascii(const unsigned char *s, size_t n, unsigned char *a)
{
    size_t i;
    memset(a, 0, COUNT);
    a[0] = (unsigned char)(n == 2 && s[0] == 'i' && s[1] == 'f');
    a[1] = a[2] = (unsigned char)(n != 0);
    for (i = 0; i < n; ++i) {
        if (s[i] < 'a' || s[i] > 'z') a[1] = 0;
        if (s[i] < '0' || s[i] > '9') a[2] = 0;
    }
    a[3] = (unsigned char)(n == 0);
    a[6] = (unsigned char)(n == 1 && s[0] < 128);
}

static void compare(re89_context **c, const unsigned char *s, size_t n,
                    const unsigned char *expected)
{
    unsigned char a[COUNT], b[COUNT];
    size_t i, k, l;
    int x, y;
    re89_match(c[0], s, n, a);
    if (expected) assert(!memcmp(expected, a, COUNT));
    for (i = 1; i < 4; ++i) {
        re89_match(c[i], s, n, b);
        assert(!memcmp(a, b, COUNT));
    }
    direct_match(s, n, b); assert(!memcmp(a, b, COUNT));
    table_match(s, n, b); assert(!memcmp(a, b, COUNT));
    x = re89_prefix(c[0], s, n, &k, a);
    for (i = 1; i < 4; ++i) {
        y = re89_prefix(c[i], s, n, &l, b);
        assert(x == y && k == l && !memcmp(a, b, COUNT));
    }
    y = direct_prefix(s, n, &l, b);
    assert(x == y && k == l && !memcmp(a, b, COUNT));
    y = table_prefix(s, n, &l, b);
    assert(x == y && k == l && !memcmp(a, b, COUNT));
}

static void enumerate(re89_context **c, unsigned char *s, size_t n)
{
    static const unsigned char alphabet[] = {'i','f','a','7','@',0,255};
    unsigned char a[COUNT], b[COUNT];
    size_t i, j, consumed, best;
    int found;
    oracle_ascii(s, n, a);
    compare(c, s, n, a);
    best = 0;
    for (i = 0; i <= n; ++i) {
        oracle_ascii(s, i, a);
        for (j = 0; j < COUNT; ++j) if (a[j]) { best = i; break; }
    }
    oracle_ascii(s, best, a);
    found = re89_prefix(c[0], s, n, &consumed, b);
    assert(found && consumed == best && !memcmp(a, b, COUNT));
    if (n == 4) return;
    for (i = 0; i < sizeof(alphabet); ++i) {
        s[n] = alphabet[i]; enumerate(c, s, n + 1);
    }
}

static void unicode(re89_context **c)
{
    static const unsigned char alpha[] = {0xce,0xb1};
    static const unsigned char omega[] = {0xcf,0x89};
    static const unsigned char max[] = {0xf4,0x8f,0xbf,0xbf};
    static const unsigned char surrogate[] = {0xed,0xa0,0x80};
    static const unsigned char overlong[] = {0xc0,0x80};
    static const unsigned char too_big[] = {0xf4,0x90,0x80,0x80};
    static const unsigned char greek[] = {0,0,0,0,0,1,1};
    static const unsigned char any[] = {0,0,0,0,0,0,1};
    static const unsigned char none[] = {0,0,0,0,0,0,0};
    compare(c, alpha, sizeof(alpha), greek);
    compare(c, omega, sizeof(omega), greek);
    compare(c, max, sizeof(max), any);
    compare(c, surrogate, sizeof(surrogate), none);
    compare(c, overlong, sizeof(overlong), none);
    compare(c, too_big, sizeof(too_big), none);
    compare(c, alpha, 1, none);
}

static void syntax(void)
{
    const char *bad[] = {"(", "[a", "[z-a]", "a**", "\\1", "\\uD800",
                         "a{2}", "(?=a)", "^a", "a$", "\\U00110000"};
    re89_pattern p;
    re89_error e;
    re89_limits lim;
    size_t i;
    for (i = 0; i < sizeof(bad)/sizeof(bad[0]); ++i) {
        p.data = bad[i]; p.length = strlen(bad[i]);
        assert(!re89_compile(&p, 1, NULL, &e) && e.message && e.pattern == 0);
    }
    p.data = "abcdef"; p.length = 6;
    lim.max_nfa_states = 4; lim.max_dfa_states = 16; lim.max_depth = 8;
    assert(!re89_compile(&p, 1, &lim, &e));
}

static void lexer(void)
{
    static const char *const patterns[] = {"a", "a*b", "()", "[ ]+"};
    re89_program *p;
    re89_lexer *l;
    unsigned char *input, a[4];
    size_t i, offset, length, n;
    n = 20000;
    input = (unsigned char *)malloc(n);
    assert(input); memset(input, 'a', n);
    p = compile(patterns, 4);
    l = re89_lexer_new(p, input, n, 0); assert(l);
    for (i = 0; i < n; ++i) {
        assert(re89_lexer_next(l, &offset, &length, a) == 1);
        assert(offset == i && length == 1 && a[0] && !a[1] && !a[2]);
    }
    assert(re89_lexer_next(l, &offset, &length, a) == 0);
    re89_lexer_free(l);
    input[n - 1] = 'b';
    l = re89_lexer_new(p, input, n, 0); assert(l);
    assert(re89_lexer_next(l, &offset, &length, a) == 1);
    assert(offset == 0 && length == n && !a[0] && a[1]);
    re89_lexer_free(l);
    input[0] = '@';
    l = re89_lexer_new(p, input, n, 0); assert(l);
    assert(re89_lexer_next(l, &offset, &length, a) == -1);
    assert(offset == 0 && length == 0);
    re89_lexer_free(l); re89_program_free(p); free(input);
}

static void algebra(void)
{
    static const char *const v[] = {"(a|b)*abb", "a?b+", "[^a]", "[]a", "[^]"};
    re89_program *p;
    re89_context *c;
    unsigned char a[5];
    p = compile(v, 5);
    c = re89_context_new(p, RE89_DFA, 0); assert(c);
    re89_match(c, (const unsigned char *)"abb", 3, a);
    assert(a[0] && a[1] && !a[2] && !a[3] && !a[4]);
    re89_match(c, (const unsigned char *)"b", 1, a);
    assert(!a[0] && a[1] && a[2] && !a[3] && a[4]);
    re89_context_free(c); re89_program_free(p);
}

int main(void)
{
    re89_program *p;
    re89_context *c[4];
    unsigned char word[4] = {0, 0, 0, 0};
    size_t i;
    p = compile(source, COUNT);
    c[0] = re89_context_new(p, RE89_NFA, 0);
    c[1] = re89_context_new(p, RE89_ADAPTIVE, 1);
    c[2] = re89_context_new(p, RE89_ADAPTIVE, 16);
    c[3] = re89_context_new(p, RE89_DFA, 0);
    for (i = 0; i < 4; ++i) assert(c[i]);
    assert(!re89_context_new(p, RE89_DFA, 1));
    enumerate(c, word, 0);
    unicode(c);
    for (i = 0; i < 4; ++i) re89_context_free(c[i]);
    re89_program_free(p);
    syntax(); lexer(); algebra();
    puts("libre89 tests passed");
    return 0;
}
