#include "cat89.h"
#include "cat89/predicate.h"
#include <cat89/finset.h>
#include <limits.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

static void check_size(size_t n)
{
    cat89_category *c = NULL, *foreign = NULL;
    cat89_eq *eq = NULL;
    cat89_predicate_doctrine *d = NULL;
    const cat89_obj *a = NULL, *b = NULL, *other = NULL;
    cat89_mor *p = NULL, *q = NULL, *r = NULL, *id = NULL, *f = NULL;
    size_t map[2 * sizeof(unsigned long) * CHAR_BIT + 1];
    size_t values[2 * sizeof(unsigned long) * CHAR_BIT + 1];
    size_t i;
    int equal;
    T_STATUS(cat89_finset_category_new(NULL, &c, &eq), CAT89_OK);
    T_STATUS(cat89_finset_predicate_new(c, NULL, &d), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, n, &a), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 2, &b), CAT89_OK);
    for (i = 0; i < n; ++i)
    {
        map[i] = i % 3 == 0 ? 1U : 0U;
    }
    T_STATUS(cat89_finset_mor(c, a, b, map, n, &p), CAT89_OK);
    T_STATUS(cat89_identity(c, a, &id), CAT89_OK);
    T_STATUS(cat89_compose(c, p, id, &f), CAT89_OK);
    T_STATUS(cat89_mor_equal(eq, p, f, &equal), CAT89_OK);
    T_ASSERT(equal);
    T_STATUS(cat89_predicate_not(d, p, &q), CAT89_OK);
    T_STATUS(cat89_predicate_join(d, p, q, &r), CAT89_OK);
    T_STATUS(cat89_finset_copy(c, r, values, n), CAT89_OK);
    for (i = 0; i < n; ++i)
    {
        T_EQ_UL(values[i], 1);
    }
    T_STATUS(cat89_finset_copy(c, p, values, n), CAT89_OK);
    for (i = 0; i < n; ++i)
    {
        T_EQ_UL(values[i], map[i]);
    }
    T_STATUS(cat89_finset_copy(c, p, values, n + 1), CAT89_DOMAIN);
    T_STATUS(cat89_finset_category_new(NULL, &foreign, NULL), CAT89_OK);
    T_STATUS(cat89_finset_obj(foreign, n, &other), CAT89_OK);
    T_ASSERT(!cat89_owns_obj(c, other));
    T_STATUS(cat89_finset_copy(foreign, p, values, n), CAT89_INVALID);
    cat89_category_release(foreign);
    cat89_mor_release(c, f);
    cat89_mor_release(c, id);
    cat89_mor_release(c, r);
    cat89_mor_release(c, q);
    cat89_mor_release(c, p);
    cat89_predicate_release(d);
    cat89_eq_release(eq);
    cat89_category_release(c);
}

int main(void)
{
    T_START();
    check_size(0);
    check_size(1);
    check_size(2);
    check_size(sizeof(unsigned long) * CHAR_BIT);
    check_size(2 * sizeof(unsigned long) * CHAR_BIT + 1);
    return T_END() ? 0 : 1;
}
