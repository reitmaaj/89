/* test_stress.c - bounded large workloads complete with the expected shape. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

static char *make_facts(size_t n, size_t *out_len)
{
    size_t cap;
    char *buf;
    size_t len;
    size_t i;

    cap = n * 32 + 1;
    buf = (char *)malloc(cap);
    T_ASSERT(buf != NULL);
    if (buf == NULL)
    {
        *out_len = 0;
        return NULL;
    }
    len = 0;
    for (i = 0; i < n; i = i + 1)
    {
        len += (size_t)sprintf(buf + len, "f%lu(%lu).\n", (unsigned long)i,
                               (unsigned long)i);
    }
    *out_len = len;
    return buf;
}

static void test_many_facts(void)
{
    char *buf;
    size_t len;
    dlx89_program *p;
    dlx89_error e;

    buf = make_facts(20000, &len);
    if (buf == NULL)
    {
        return;
    }
    p = NULL;
    e.status = DLX89_OK;
    T_STATUS(dlx89_parse(&p, buf, len, NULL, &e), DLX89_OK);
    if (p != NULL)
    {
        T_EQ_SIZE(dlx89_program_clause_count(p), 20000);
        dlx89_program_destroy(p);
    }
    free(buf);
}

static void test_wide_rule(void)
{
    size_t n;
    size_t cap;
    char *buf;
    size_t len;
    size_t i;
    dlx89_program *p;
    dlx89_error e;

    n = 4000;
    cap = n * 24 + 64;
    buf = (char *)malloc(cap);
    T_ASSERT(buf != NULL);
    if (buf == NULL)
    {
        return;
    }
    len = 0;
    len += (size_t)sprintf(buf + len, "p(x) :- ");
    for (i = 0; i < n; i = i + 1)
    {
        if (i != 0)
        {
            len += (size_t)sprintf(buf + len, ", ");
        }
        len += (size_t)sprintf(buf + len, "q%lu(x)", (unsigned long)i);
    }
    len += (size_t)sprintf(buf + len, ".\n");
    p = NULL;
    e.status = DLX89_OK;
    T_STATUS(dlx89_parse(&p, buf, len, NULL, &e), DLX89_OK);
    if (p != NULL)
    {
        const dlx89_clause *c;

        c = dlx89_program_clause_at(p, 0);
        T_ASSERT(c != NULL);
        T_EQ_SIZE(c->body_count, n);
        dlx89_program_destroy(p);
    }
    free(buf);
}

int main(void)
{
    test_many_facts();
    test_wide_rule();
    return dlx89_test_summary();
}
