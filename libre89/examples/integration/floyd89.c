/* Operator-precedence parsing with regular NUMBER tokens. The lexer
 * consumes multi-digit numbers; precedence remains in libfloyd89. */
#include "re89.h"
#include "re89_lexer.h"
#include <floyd89/grammar.h>
#include <assert.h>
#include <string.h>

enum { NUM, PLUS, MUL, LP, RP, SPACE };
enum { EXPR, TERM, FACTOR };
#define T(x) {FLOYD89_TERMINAL,x}
#define N(x) {FLOYD89_NONTERMINAL,x}

static floyd89_program *grammar(void)
{
    static const floyd89_grammar_symbol symbols[] = {
        N(EXPR),T(PLUS),N(TERM),N(TERM),
        N(TERM),T(MUL),N(FACTOR),N(FACTOR),
        T(LP),N(EXPR),T(RP),T(NUM)
    };
    static const floyd89_grammar_rule rules[] = {
        {EXPR,0,3},{EXPR,3,1},{TERM,4,3},{TERM,7,1},
        {FACTOR,8,3},{FACTOR,11,1}
    };
    floyd89_grammar_tables t = {5,3,EXPR,symbols,12,rules,6};
    floyd89_grammar *g;
    floyd89_opa *a;
    floyd89_program *p;
    assert(floyd89_grammar_new(&t,&g) == FLOYD89_OK);
    assert(floyd89_grammar_compile(g,0,&a,NULL) == FLOYD89_OK);
    assert(floyd89_determinize(a,128,20000,&p) == FLOYD89_OK);
    floyd89_opa_free(a); floyd89_grammar_free(g);
    return p;
}

static int recognize(const re89_program *r, const floyd89_program *p,
                     const char *input)
{
    re89_lexer *l;
    floyd89_machine *m;
    unsigned char flags[6];
    size_t offset,length,id;
    int rc;
    floyd89_status status;
    l = re89_lexer_new(r,(const unsigned char *)input,strlen(input),0);
    assert(l);
    assert(floyd89_machine_new(p,0,&m) == FLOYD89_OK);
    rc = 0; status = FLOYD89_OK;
    while (status == FLOYD89_OK && (rc = re89_lexer_next(l,&offset,&length,flags)) == 1) {
        if (flags[SPACE]) continue;
        for (id = 0; id < SPACE && !flags[id]; ++id) {}
        assert(id < SPACE);
        status = floyd89_machine_feed(m,id);
    }
    if (rc < 0) status = FLOYD89_REJECTED;
    if (status == FLOYD89_OK) status = floyd89_machine_finish(m);
    floyd89_machine_free(m); re89_lexer_free(l);
    return status == FLOYD89_OK;
}

int main(void)
{
    static const re89_pattern rules[] = {
        {"[0-9]+",6},{"\\+",2},{"\\*",2},{"\\(",2},{"\\)",2},
        {"[ \\t\\r\\n]+",sizeof("[ \\t\\r\\n]+")-1}
    };
    re89_program *r;
    floyd89_program *p;
    r = re89_compile(rules,6,NULL,NULL); assert(r);
    p = grammar();
    assert(recognize(r,p,"12 + (345 * 6)"));
    assert(recognize(r,p,"1+2*3"));
    assert(!recognize(r,p,"(1+2"));
    assert(!recognize(r,p,"1++2"));
    assert(!recognize(r,p,"1 2"));
    assert(!recognize(r,p,""));
    floyd89_program_free(p); re89_program_free(r);
    puts("libfloyd89 token integration passed");
    return 0;
}
