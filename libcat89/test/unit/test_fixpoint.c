#include "cat89.h"
#include <cat89/finset.h>
#include <cat89/fixpoint.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

struct context
{
    cat89_category *category;
    const cat89_obj *domain;
    const cat89_obj *truth;
};

static cat89_status step(void *ctx, cat89_mor *current, cat89_mor **out)
{
    struct context *c = ctx;
    size_t map[4];
    size_t i;
    size_t prev = 1;
    size_t value;
    cat89_status st;

    for (i = 0; i < 4; ++i)
    {
        st = cat89_finset_apply(c->category, current, i, &value);
        if (st != CAT89_OK)
        {
            return st;
        }
        map[i] = prev != 0 || value != 0 ? 1 : 0;
        prev = value;
    }
    return cat89_finset_mor(c->category, c->domain, c->truth, map, 4, out);
}

int main(void)
{
    struct context c;
    cat89_eq *eq = NULL;
    cat89_mor *seed = NULL;
    cat89_mor *result = NULL;
    size_t map[] = {0, 0, 0, 0};
    size_t n;

    T_START();
    T_STATUS(cat89_finset_category_new(NULL, &c.category, &eq), CAT89_OK);
    T_STATUS(cat89_finset_obj(c.category, 4, &c.domain), CAT89_OK);
    T_STATUS(cat89_finset_obj(c.category, 2, &c.truth), CAT89_OK);
    T_STATUS(cat89_finset_mor(c.category, c.domain, c.truth, map, 4, &seed),
             CAT89_OK);
    T_STATUS(
        cat89_fixpoint_iterate(c.category, eq, seed, step, &c, 3, &result, &n),
        CAT89_NOT_FOUND);
    T_ASSERT(result == NULL);
    T_EQ_UL(n, 3);
    T_STATUS(
        cat89_fixpoint_iterate(c.category, eq, seed, step, &c, 5, &result, &n),
        CAT89_OK);
    T_EQ_UL(n, 5);
    T_STATUS(cat89_finset_apply(c.category, result, 3, &n), CAT89_OK);
    T_EQ_UL(n, 1);
    cat89_mor_release(c.category, seed);
    cat89_mor_release(c.category, result);
    cat89_eq_release(eq);
    cat89_category_release(c.category);
    return T_END() ? 0 : 1;
}
