#include "re89.h"
#include "re89_lexer.h"
#include "direct.h"
#include <stddef.h>
int main()
{
    re89_pattern p = {"a", 1};
    re89_program *r = re89_compile(&p, 1, 0, 0);
    unsigned char flags[direct_PATTERN_COUNT];
    if (!r) return 1;
    re89_lexer *lexer = re89_lexer_new(
        r, reinterpret_cast<const unsigned char *>("a"), 1, 0);
    if (!lexer) { re89_program_free(r); return 1; }
    size_t offset = 0, length = 0;
    unsigned char lex_flags[1];
    int token = re89_lexer_next(lexer, &offset, &length, lex_flags);
    re89_lexer_free(lexer);
    if (token != 1 || offset != 0 || length != 1 || !lex_flags[0]) {
        re89_program_free(r);
        return 1;
    }
    direct_match(reinterpret_cast<const unsigned char *>("if"), 2, flags);
    re89_program_free(r);
    return flags[direct_ID_KEYWORD] ? 0 : 1;
}
