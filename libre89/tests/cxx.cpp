#include "re89.h"
#include "re89_lexer.h"
#include "direct.h"
int main()
{
    re89_pattern p = {"a", 1};
    re89_program *r = re89_compile(&p, 1, 0, 0);
    unsigned char flags[direct_PATTERN_COUNT];
    if (!r) return 1;
    direct_match(reinterpret_cast<const unsigned char *>("if"), 2, flags);
    re89_program_free(r);
    return flags[direct_ID_KEYWORD] ? 0 : 1;
}
