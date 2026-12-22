/* Line protocol: one ASCII expression per line. For every binary word
 * of lengths 0..5, write acceptance and longest-prefix length+1 as
 * two ASCII digits. Zero in the second digit means no accepted prefix. */
#include "re89.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int probe(const char *pattern)
{
    re89_pattern p;
    re89_program *r;
    re89_context *c[4];
    unsigned char word[5], a, b;
    size_t i, n, mask, k, consumed, other;
    int x, y;
    p.data = pattern; p.length = strlen(pattern);
    r = re89_compile(&p, 1, NULL, NULL);
    if (!r) return 0;
    c[0] = re89_context_new(r, RE89_NFA, 0);
    c[1] = re89_context_new(r, RE89_ADAPTIVE, 1);
    c[2] = re89_context_new(r, RE89_ADAPTIVE, 4);
    c[3] = re89_context_new(r, RE89_DFA, 0);
    for (i = 0; i < 4; ++i) assert(c[i]);
    for (n = 0; n <= 5; ++n) {
        for (mask = 0; mask < ((size_t)1 << n); ++mask) {
            for (k = 0; k < n; ++k)
                word[k] = (unsigned char)((mask & ((size_t)1 << k)) ? 'b' : 'a');
            re89_match(c[0], word, n, &a);
            x = re89_prefix(c[0], word, n, &consumed, &b);
            putchar('0' + a);
            putchar('0' + (x ? (int)consumed + 1 : 0));
            for (i = 1; i < 4; ++i) {
                re89_match(c[i], word, n, &b); assert(a == b);
                y = re89_prefix(c[i], word, n, &other, &b);
                assert(x == y && consumed == other && b == (unsigned char)x);
            }
        }
    }
    putchar('\n');
    for (i = 0; i < 4; ++i) re89_context_free(c[i]);
    re89_program_free(r);
    return 1;
}

int main(void)
{
    char line[2048], *end;
    while (fgets(line, sizeof(line), stdin)) {
        end = strchr(line, '\n');
        if (!end) return 1;
        *end = 0;
        if (!probe(line)) return 1;
    }
    return ferror(stdin) || ferror(stdout) ? 1 : 0;
}
