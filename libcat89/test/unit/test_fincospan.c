#include "cat89.h"
#include <cat89/fincospan.h>
#include <cat89/finset.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

int main(void)
{
    cat89_category *sets = NULL;
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    const cat89_obj *zero;
    const cat89_obj *one;
    const cat89_obj *two;
    const cat89_obj *apex;
    cat89_mor *empty = NULL;
    cat89_mor *one_to_two = NULL;
    cat89_mor *other = NULL;
    cat89_mor *f = NULL;
    cat89_mor *g = NULL;
    cat89_mor *h = NULL;
    cat89_mor *id = NULL;
    cat89_mor *out = NULL;
    cat89_mor *l = NULL;
    cat89_mor *r = NULL;
    size_t map[] = {0};
    size_t perm[] = {1};
    size_t n;
    int equal;

    T_START();
    T_STATUS(cat89_finset_category_new(NULL, &sets, NULL), CAT89_OK);
    T_STATUS(cat89_finset_obj(sets, 0, &zero), CAT89_OK);
    T_STATUS(cat89_finset_obj(sets, 1, &one), CAT89_OK);
    T_STATUS(cat89_finset_obj(sets, 2, &two), CAT89_OK);
    T_STATUS(cat89_fincospan_category_new(sets, NULL, &c, &eq), CAT89_OK);
    T_STATUS(cat89_finset_mor(sets, zero, two, NULL, 0, &empty), CAT89_OK);
    T_STATUS(cat89_finset_mor(sets, one, two, map, 1, &one_to_two), CAT89_OK);
    T_STATUS(cat89_finset_mor(sets, one, two, perm, 1, &other), CAT89_OK);
    T_STATUS(cat89_fincospan_mor_new(c, empty, one_to_two, &f), CAT89_OK);
    T_STATUS(cat89_fincospan_mor_new(c, empty, other, &g), CAT89_OK);
    T_STATUS(cat89_mor_equal(eq, f, g, &equal), CAT89_OK);
    T_ASSERT(equal);
    T_STATUS(cat89_fincospan_mor_new(c, one_to_two, empty, &h), CAT89_OK);
    T_STATUS(cat89_identity(c, one, &id), CAT89_OK);
    T_STATUS(cat89_compose(c, id, f, &out), CAT89_OK);
    T_STATUS(cat89_mor_equal(eq, f, out, &equal), CAT89_OK);
    T_ASSERT(equal);
    cat89_mor_release(c, out);
    T_STATUS(cat89_compose(c, h, f, &out), CAT89_OK);
    T_STATUS(cat89_fincospan_legs(c, out, &apex, &l, &r), CAT89_OK);
    T_STATUS(cat89_finset_cardinality(sets, apex, &n), CAT89_OK);
    /* Two pre-existing isolated points plus glued middle boundary. */
    T_EQ_UL(n, 3);
    cat89_mor_release(sets, l);
    cat89_mor_release(sets, r);
    cat89_mor_release(c, out);
    cat89_mor_release(c, id);
    cat89_mor_release(c, f);
    cat89_mor_release(c, g);
    cat89_mor_release(c, h);
    cat89_mor_release(sets, empty);
    cat89_mor_release(sets, one_to_two);
    cat89_mor_release(sets, other);
    cat89_eq_release(eq);
    cat89_category_release(c);
    cat89_category_release(sets);
    return T_END() ? 0 : 1;
}
