#include "cat89.h"
#include <cat89/finset.h>
#include <cat89/finset_reachability.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

static void check(cat89_finset_reachability *r, cat89_category *c,
                  const cat89_obj *e, const cat89_obj *truth, cat89_mor *seed,
                  const size_t *open, size_t a, size_t b, size_t d)
{
    cat89_mor *p = NULL;
    size_t distances[4];
    T_STATUS(cat89_finset_mor(c, e, truth, open, 4, &p), CAT89_OK);
    T_STATUS(cat89_finset_reachability_update(r, seed, p, distances, 4),
             CAT89_OK);
    T_EQ_UL(distances[0], a);
    T_EQ_UL(distances[1], b);
    T_EQ_UL(distances[2], d);
    T_EQ_UL(distances[3], 0);
    cat89_mor_release(c, p);
}

int main(void)
{
    cat89_category *c = NULL;
    cat89_finset_reachability *r = NULL;
    const cat89_obj *v = NULL, *e = NULL, *truth = NULL;
    cat89_mor *s = NULL, *t = NULL, *seed = NULL;
    size_t source[] = {0, 1, 2, 0}, target[] = {1, 2, 3, 3};
    size_t seeds[] = {0, 0, 0, 1};
    size_t chain[] = {1, 1, 1, 0}, shortcut[] = {1, 1, 1, 1};
    size_t cut[] = {1, 0, 1, 0};
    size_t no_seeds[] = {0, 0, 0, 0};
    size_t result[4];
    cat89_mor *none = NULL, *enabled = NULL;
    T_START();
    T_STATUS(cat89_finset_category_new(NULL, &c, NULL), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 4, &v), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 4, &e), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 2, &truth), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, e, v, source, 4, &s), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, e, v, target, 4, &t), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, v, truth, seeds, 4, &seed), CAT89_OK);
    T_STATUS(cat89_finset_reachability_new(c, s, t, NULL, &r), CAT89_OK);
    check(r, c, e, truth, seed, chain, 3, 2, 1);
    check(r, c, e, truth, seed, chain, 3, 2, 1);
    check(r, c, e, truth, seed, shortcut, 1, 2, 1);
    check(r, c, e, truth, seed, cut, (size_t)-1, (size_t)-1, 1);
    check(r, c, e, truth, seed, chain, 3, 2, 1);
    T_STATUS(cat89_finset_mor(c, v, truth, no_seeds, 4, &none), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, e, truth, chain, 4, &enabled), CAT89_OK);
    T_STATUS(cat89_finset_reachability_update(r, none, enabled, result, 4),
             CAT89_OK);
    T_EQ_UL(result[0], (size_t)-1);
    T_EQ_UL(result[3], (size_t)-1);
    T_STATUS(cat89_finset_reachability_update(r, seed, enabled, result, 3),
             CAT89_DOMAIN);
    check(r, c, e, truth, seed, chain, 3, 2, 1);
    cat89_mor_release(c, none);
    cat89_mor_release(c, enabled);
    cat89_finset_reachability_release(r);
    cat89_mor_release(c, seed);
    cat89_mor_release(c, s);
    cat89_mor_release(c, t);
    cat89_category_release(c);
    return T_END() ? 0 : 1;
}
