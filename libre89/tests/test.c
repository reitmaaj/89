#include "direct.h"
#include "re89.h"
#include "re89_lexer.h"
#include "table.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COUNT 18
static const char *const source[COUNT] = {
    "if", "[a-z]+", "[0-9]+", "()", "[]", "[\\u03b1-\\u03c9]+", ".",
    "a{3}", "a{2,5}", "a{2,}", "a{,5}", "(if|a){2}", ".{2}",
    "\\u00e9", "e\\u0301", "[^a]{2}", "a{0}", "\\{3\\}"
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

static int group_word(const unsigned char *s, size_t n)
{
    return (n == 1 && s[0] == 'a') || (n == 2 && !memcmp(s, "if", 2));
}

static void oracle_ascii(const unsigned char *s, size_t n, unsigned char *a)
{
    size_t i;
    int all_a, ascii, not_a;
    memset(a, 0, COUNT);
    a[0] = (unsigned char)(n == 2 && s[0] == 'i' && s[1] == 'f');
    a[1] = a[2] = (unsigned char)(n != 0);
    all_a = ascii = not_a = 1;
    for (i = 0; i < n; ++i) {
        if (s[i] < 'a' || s[i] > 'z') a[1] = 0;
        if (s[i] < '0' || s[i] > '9') a[2] = 0;
        if (s[i] != 'a') all_a = 0;
        if (s[i] >= 128) ascii = 0;
        if (s[i] == 'a') not_a = 0;
    }
    a[3] = (unsigned char)(n == 0);
    a[6] = (unsigned char)(n == 1 && s[0] < 128);
    a[7] = (unsigned char)(all_a && n == 3);
    a[8] = (unsigned char)(all_a && n >= 2 && n <= 5);
    a[9] = (unsigned char)(all_a && n >= 2);
    a[10] = (unsigned char)(all_a && n <= 5);
    for (i = 1; i < n; ++i)
        if (group_word(s, i) && group_word(s + i, n - i)) a[11] = 1;
    a[12] = (unsigned char)(ascii && n == 2);
    a[15] = (unsigned char)(ascii && not_a && n == 2);
    a[16] = a[3];
    a[17] = (unsigned char)(n == 3 && !memcmp(s, "{3}", 3));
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
    static const unsigned char alphabet[] = {'i','f','a','7','@',0,255,'\n'};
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
    static const unsigned char composed[] = {0xc3,0xa9};
    static const unsigned char decomposed[] = {'e',0xcc,0x81};
    static const unsigned char flag[] = {0xf0,0x9f,0x87,0xab,0xf0,0x9f,0x87,0xae};
    static const unsigned char zalgo[] = {'a',0xcc,0x81,0xcc,0x80};
    static const unsigned char greek[COUNT] = {0,0,0,0,0,1,1};
    static const unsigned char any[COUNT] = {0,0,0,0,0,0,1};
    static const unsigned char none[COUNT] = {0};
    compare(c, alpha, sizeof(alpha), greek);
    compare(c, omega, sizeof(omega), greek);
    compare(c, max, sizeof(max), any);
    compare(c, surrogate, sizeof(surrogate), none);
    compare(c, overlong, sizeof(overlong), none);
    compare(c, too_big, sizeof(too_big), none);
    compare(c, alpha, 1, none);
    {
        unsigned char expected[COUNT];
        memset(expected, 0, COUNT);
        expected[6] = expected[13] = 1;
        compare(c, composed, sizeof(composed), expected);
        memset(expected, 0, COUNT);
        expected[12] = expected[14] = expected[15] = 1;
        compare(c, decomposed, sizeof(decomposed), expected);
        expected[14] = 0;
        compare(c, flag, sizeof(flag), expected);
        compare(c, zalgo, sizeof(zalgo), none);
    }
}

static void syntax(void)
{
    const char *bad[] = {"(", "[a", "[z-a]", "a**", "\\1", "\\uD800",
                         "a{}", "a{,}", "a{2", "a{2,1}", "a{-1}", "a{+2}",
                         "a{2, 5}", "a{2,3,4}", "a{2}*", "a*{2}", "a{2}{3}",
                         "{2}", "a{,5", "(?=a)", "^a", "a$", "\\U00110000"};
    re89_pattern p;
    re89_error e;
    re89_limits lim;
    size_t i;
    char overflow[sizeof(size_t) * CHAR_BIT + 5];
    for (i = 0; i < sizeof(bad)/sizeof(bad[0]); ++i) {
        p.data = bad[i]; p.length = strlen(bad[i]);
        assert(!re89_compile(&p, 1, NULL, &e) && e.message && e.pattern == 0);
    }
    p.data = "abcdef"; p.length = 6;
    lim.max_nfa_states = 4; lim.max_dfa_states = 16; lim.max_depth = 8;
    assert(!re89_compile(&p, 1, &lim, &e));
    p.data = "a{100000}"; p.length = strlen(p.data);
    assert(!re89_compile(&p, 1, NULL, &e));
    overflow[0] = 'a'; overflow[1] = '{';
    memset(overflow + 2, '9', sizeof(overflow) - 4);
    overflow[sizeof(overflow) - 2] = '}'; overflow[sizeof(overflow) - 1] = 0;
    p.data = overflow; p.length = strlen(overflow);
    assert(!re89_compile(&p, 1, NULL, &e));
    assert(e.message && !strcmp(e.message, "repetition bound overflow"));
}

static void raw_scalars(void)
{
    static const char pattern[] = {(char)0xce,(char)0xb1,'{','2','}'};
    static const char nul_pattern[] = {0,'{','2','}'};
    static const char malformed[] = {(char)0xc0,(char)0x80,'{','2','}'};
    static const unsigned char pair[] = {0xce,0xb1,0xce,0xb1};
    static const unsigned char nul_pair[] = {0,0};
    re89_pattern rules[2];
    re89_program *p;
    re89_context *c;
    unsigned char flags[2];
    re89_error e;
    rules[0].data = pattern; rules[0].length = sizeof(pattern);
    rules[1].data = nul_pattern; rules[1].length = sizeof(nul_pattern);
    p = re89_compile(rules, 2, NULL, NULL); assert(p);
    c = re89_context_new(p, RE89_DFA, 0); assert(c);
    re89_match(c, pair, sizeof(pair), flags);
    assert(flags[0] && !flags[1]);
    re89_match(c, pair, 2, flags);
    assert(!flags[0] && !flags[1]);
    re89_match(c, nul_pair, sizeof(nul_pair), flags);
    assert(!flags[0] && flags[1]);
    re89_context_free(c); re89_program_free(p);
    rules[1].data = malformed; rules[1].length = sizeof(malformed);
    assert(!re89_compile(rules, 2, NULL, &e));
    assert(e.pattern == 1 && e.message);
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

static void counted_lexer(void)
{
    static const char *const patterns[] = {"a{,3}", "a{2,3}", "b{2,}", "a{0}"};
    static const unsigned char input[] = "aaaabb";
    re89_program *p;
    re89_lexer *l;
    unsigned char a[4];
    size_t off, len;
    p = compile(patterns, 4);
    l = re89_lexer_new(p, input, sizeof(input) - 1, 0); assert(l);
    assert(re89_lexer_next(l, &off, &len, a) == 1);
    assert(off == 0 && len == 3 && a[0] && a[1] && !a[2] && !a[3]);
    assert(re89_lexer_next(l, &off, &len, a) == 1);
    assert(off == 3 && len == 1 && a[0] && !a[1] && !a[2] && !a[3]);
    assert(re89_lexer_next(l, &off, &len, a) == 1);
    assert(off == 4 && len == 2 && !a[0] && !a[1] && a[2] && !a[3]);
    assert(re89_lexer_next(l, &off, &len, a) == 0);
    re89_lexer_free(l); re89_program_free(p);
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
    {
        static const unsigned char samples[][7] = {"aaaaa", "aaaaaa", "{3}"};
        unsigned char expected[COUNT];
        size_t n;
        for (i = 0; i < sizeof(samples)/sizeof(samples[0]); ++i) {
            n = strlen((const char *)samples[i]);
            oracle_ascii(samples[i], n, expected);
            compare(c, samples[i], n, expected);
        }
    }
    for (i = 0; i < 4; ++i) re89_context_free(c[i]);
    re89_program_free(p);
    syntax(); raw_scalars(); lexer(); counted_lexer(); algebra();
    puts("libre89 tests passed");
    return 0;
}
