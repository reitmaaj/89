/* Runtime regular lexer + visibly pushdown recognizer. Token-to-stack
 * action assignment remains exclusively in the grammar. */
#include "re89.h"
#include "re89_lexer.h"
#include <vppg89.h>
#include <assert.h>
#include <string.h>

static vppg89_program *grammar(void)
{
    static const vppg89_kind kinds[] = {
        VPPG89_CALL,VPPG89_RETURN,VPPG89_INTERNAL
    };
    static const vppg89_rule rules[] = {
        {VPPG89_EPSILON,0,0,0,0,0},
        {VPPG89_STEP,0,2,0,0,0},
        {VPPG89_MATCH,0,0,0,1,0}
    };
    vppg89_grammar *g;
    vppg89_program *p;
    assert(vppg89_grammar_new(1,0,kinds,3,rules,3,&g) == VPPG89_OK);
    assert(vppg89_compile(g,128,100000,&p) == VPPG89_OK);
    vppg89_grammar_free(g);
    return p;
}

static int recognize(const re89_program *r, const vppg89_program *p,
                     const char *input)
{
    re89_lexer *l;
    vppg89_machine *m;
    unsigned char flags[4];
    size_t offset, length, id;
    int rc;
    vppg89_status status;
    l = re89_lexer_new(r,(const unsigned char *)input,strlen(input),0);
    assert(l);
    assert(vppg89_machine_new(p,0,&m) == VPPG89_OK);
    status = VPPG89_OK; rc = 0;
    while (status == VPPG89_OK && (rc = re89_lexer_next(l,&offset,&length,flags)) == 1) {
        if (flags[3]) continue;
        for (id = 0; id < 3 && !flags[id]; ++id) {}
        assert(id < 3);
        status = vppg89_machine_feed(m,id);
    }
    if (rc < 0) status = VPPG89_REJECTED;
    if (status == VPPG89_OK) status = vppg89_machine_finish(m);
    vppg89_machine_free(m); re89_lexer_free(l);
    return status == VPPG89_OK;
}

int main(void)
{
    static const re89_pattern rules[] = {
        {"\\(",2},{"\\)",2},{"x+",2},{"[ \\t\\r\\n]+",sizeof("[ \\t\\r\\n]+")-1}
    };
    re89_program *r;
    vppg89_program *p;
    r = re89_compile(rules,4,NULL,NULL); assert(r);
    p = grammar();
    assert(recognize(r,p,""));
    assert(recognize(r,p,"((xx) x)"));
    assert(recognize(r,p,"x (x) xx"));
    assert(!recognize(r,p,"(x"));
    assert(!recognize(r,p,"x)"));
    assert(!recognize(r,p,"y"));
    vppg89_program_free(p); re89_program_free(r);
    puts("libvppg89 token integration passed");
    return 0;
}
