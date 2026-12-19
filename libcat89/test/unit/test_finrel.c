#include "cat89.h"
#include <cat89/finrel.h>
#include <cat89/finset.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

static void exhaustive(void)
{
    cat89_category *sets = NULL;
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    const cat89_obj *a;
    cat89_mor *r[16];
    cat89_mor *id = NULL;
    cat89_mor *out = NULL;
    cat89_mor *op = NULL;
    cat89_mor *again = NULL;
    cat89_finrel_pair pairs[4];
    unsigned mask;
    unsigned other;
    unsigned expected;
    unsigned i;
    unsigned j;
    unsigned k;
    size_t n;
    int equal;

    T_STATUS(cat89_finset_category_new(NULL, &sets, NULL), CAT89_OK);
    T_STATUS(cat89_finset_obj(sets, 2, &a), CAT89_OK);
    T_STATUS(cat89_finrel_category_new(sets, NULL, &c, &eq), CAT89_OK);
    for (mask = 0; mask < 16; ++mask)
    {
        n = 0;
        for (i = 0; i < 4; ++i)
        {
            if ((mask & (1U << i)) != 0)
            {
                pairs[n].source = i / 2;
                pairs[n].target = i % 2;
                ++n;
            }
        }
        T_STATUS(cat89_finrel_mor_new(c, a, a, pairs, n, &r[mask]), CAT89_OK);
        T_EQ_UL(cat89_finrel_count(c, r[mask]), n);
    }
    T_STATUS(cat89_identity(c, a, &id), CAT89_OK);
    T_STATUS(cat89_mor_equal(eq, id, r[9], &equal), CAT89_OK);
    T_ASSERT(equal);
    for (mask = 0; mask < 16; ++mask)
    {
        T_STATUS(cat89_finrel_converse(c, r[mask], &op), CAT89_OK);
        T_STATUS(cat89_finrel_converse(c, op, &again), CAT89_OK);
        T_STATUS(cat89_mor_equal(eq, r[mask], again, &equal), CAT89_OK);
        T_ASSERT(equal);
        cat89_mor_release(c, op);
        cat89_mor_release(c, again);
        for (other = 0; other < 16; ++other)
        {
            expected = 0;
            for (i = 0; i < 2; ++i)
            {
                for (j = 0; j < 2; ++j)
                {
                    for (k = 0; k < 2; ++k)
                    {
                        if ((mask & (1U << (2 * i + k))) &&
                            (other & (1U << (2 * k + j))))
                        {
                            expected |= 1U << (2 * i + j);
                        }
                    }
                }
            }
            T_STATUS(cat89_compose(c, r[other], r[mask], &out), CAT89_OK);
            T_STATUS(cat89_mor_equal(eq, out, r[expected], &equal), CAT89_OK);
            T_ASSERT(equal);
            cat89_mor_release(c, out);
        }
    }
    cat89_mor_release(c, id);
    for (mask = 0; mask < 16; ++mask)
    {
        cat89_mor_release(c, r[mask]);
    }
    cat89_eq_release(eq);
    cat89_category_release(c);
    cat89_category_release(sets);
}

int main(void)
{
    T_START();
    exhaustive();
    return T_END() ? 0 : 1;
}
