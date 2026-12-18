/* test_mutation.c - Tier 14: one deliberate defect per valid source. */

#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

struct mutation
{
    const char *src;
    size_t len;
    dlx89_status want;
};

static const struct mutation cases[] = {
    {"ready().", 8, DLX89_OK},
    {"p()", 3, DLX89_ESYNTAX},
    {"p(). # x", 8, DLX89_ETOKEN},
    {"/* c */ p(x).", 13, DLX89_ETOKEN},
    {"p(x) :- .", 9, DLX89_ESYNTAX},
    {"p(x) :- q(x),.", 14, DLX89_ESYNTAX},
    {"person(x).", 10, DLX89_EFACT},
    {"pair(\"alice\", y).", 17, DLX89_EFACT},
    {"p(x) :- q(y).", 13, DLX89_EUNSAFE},
    {"p(a) :- q(\xD0\xB0).", 14, DLX89_EUNSAFE},
    {"n(01).", 6, DLX89_EINTEGER},
    {"n(-0).", 6, DLX89_EINTEGER},
    {"n(1.0).", 7, DLX89_EINTEGER},
    {"n(1e3).", 7, DLX89_EINTEGER},
    {"n(1_000).", 9, DLX89_EINTEGER},
    {"cafe\xCC\x81(\"x\").", 11, DLX89_ENFC},
    {"p(\"a\"\x80).", 8, DLX89_EUTF8},
    {"p(\"abc", 6, DLX89_ESTRING},
    {"p(\"a\\x\").", 9, DLX89_ESTRING}};

int main(void)
{
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i = i + 1)
    {
        dlx89_program *p;
        dlx89_error e;
        dlx89_status st;

        p = NULL;
        e.status = DLX89_OK;
        st = dlx89_parse(&p, cases[i].src, cases[i].len, NULL, &e);
        T_STATUS(st, cases[i].want);
        if (st == DLX89_OK)
        {
            T_ASSERT(p != NULL);
            dlx89_program_destroy(p);
        }
        else
        {
            T_ASSERT(p == NULL);
        }
    }
    return dlx89_test_summary();
}
