#include "cat89.h"
#include "cat89/presentation.h"
#include <cat89/acset.h>
#include <cat89/rewriting.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

static void square(cat89_category *c, cat89_eq *eq, cat89_mor *a, cat89_mor *b,
                   cat89_mor *d, cat89_mor *e)
{
    cat89_mor *ba = NULL;
    cat89_mor *ed = NULL;
    int equal;

    T_STATUS(cat89_compose(c, b, a, &ba), CAT89_OK);
    T_STATUS(cat89_compose(c, e, d, &ed), CAT89_OK);
    T_STATUS(cat89_mor_equal(eq, ba, ed, &equal), CAT89_OK);
    T_ASSERT(equal);
    cat89_mor_release(c, ba);
    cat89_mor_release(c, ed);
}

static void replace_edge(void)
{
    cat89_presentation_edge edges[2] = {{0, 1}, {0, 1}};
    cat89_presentation *p = NULL;
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    const cat89_obj *k;
    const cat89_obj *l;
    const cat89_obj *r;
    const cat89_obj *g;
    size_t ks[] = {0, 2};
    size_t ls[] = {1, 2};
    size_t gs[] = {2, 3};
    size_t lc[] = {0, 1};
    size_t rc[] = {1, 0};
    size_t gc[] = {0, 1, 1, 2};
    size_t interface[] = {0, 1};
    size_t match[] = {0, 0, 1};
    size_t n;
    cat89_mor *left = NULL;
    cat89_mor *right = NULL;
    cat89_mor *m = NULL;
    cat89_rewriting_result result;

    T_STATUS(cat89_presentation_new(2, 2, edges, 0, NULL, NULL, &p), CAT89_OK);
    T_STATUS(cat89_acset_category_new(p, NULL, NULL, 2, NULL, &c, &eq),
             CAT89_OK);
    T_STATUS(cat89_acset_obj(c, ks, 2, NULL, 0, &k), CAT89_OK);
    T_STATUS(cat89_acset_obj(c, ls, 2, lc, 2, &l), CAT89_OK);
    T_STATUS(cat89_acset_obj(c, ls, 2, rc, 2, &r), CAT89_OK);
    T_STATUS(cat89_acset_obj(c, gs, 2, gc, 4, &g), CAT89_OK);
    T_STATUS(cat89_acset_mor(c, k, l, interface, 2, &left), CAT89_OK);
    T_STATUS(cat89_acset_mor(c, k, r, interface, 2, &right), CAT89_OK);
    T_STATUS(cat89_acset_mor(c, l, g, match, 3, &m), CAT89_OK);
    T_STATUS(cat89_rewriting_dpo(c, left, right, m, NULL, &result), CAT89_OK);
    T_STATUS(cat89_acset_size(c, result.context, 0, &n), CAT89_OK);
    T_EQ_UL(n, 1);
    T_STATUS(cat89_acset_size(c, result.result, 0, &n), CAT89_OK);
    T_EQ_UL(n, 2);
    T_STATUS(cat89_acset_size(c, result.result, 1, &n), CAT89_OK);
    T_EQ_UL(n, 3);
    T_STATUS(cat89_acset_apply(c, result.result, 0, 0, &n), CAT89_OK);
    T_EQ_UL(n, 1);
    T_STATUS(cat89_acset_apply(c, result.result, 1, 0, &n), CAT89_OK);
    T_EQ_UL(n, 2);
    T_STATUS(cat89_acset_apply(c, result.result, 0, 1, &n), CAT89_OK);
    T_EQ_UL(n, 1);
    T_STATUS(cat89_acset_apply(c, result.result, 1, 1, &n), CAT89_OK);
    T_EQ_UL(n, 0);
    square(c, eq, left, m, result.interface_to_context, result.context_to_host);
    square(c, eq, right, result.replacement_to_result,
           result.interface_to_context, result.context_to_result);
    cat89_rewriting_result_clear(c, &result);
    T_ASSERT(result.result == NULL);
    cat89_mor_release(c, m);
    cat89_mor_release(c, right);
    cat89_mor_release(c, left);
    cat89_eq_release(eq);
    cat89_category_release(c);
    cat89_presentation_release(p);
}

static void dangling(void)
{
    cat89_presentation_edge edges[2] = {{0, 1}, {0, 1}};
    cat89_presentation *p = NULL;
    cat89_category *c = NULL;
    const cat89_obj *empty;
    const cat89_obj *l;
    const cat89_obj *g;
    size_t zs[] = {0, 0};
    size_t ls[] = {0, 1};
    size_t gs[] = {1, 2};
    size_t gc[] = {0, 1};
    size_t match[] = {0};
    cat89_mor *left = NULL;
    cat89_mor *right = NULL;
    cat89_mor *m = NULL;
    cat89_rewriting_result result;

    T_STATUS(cat89_presentation_new(2, 2, edges, 0, NULL, NULL, &p), CAT89_OK);
    T_STATUS(cat89_acset_category_new(p, NULL, NULL, 2, NULL, &c, NULL),
             CAT89_OK);
    T_STATUS(cat89_acset_obj(c, zs, 2, NULL, 0, &empty), CAT89_OK);
    T_STATUS(cat89_acset_obj(c, ls, 2, NULL, 0, &l), CAT89_OK);
    T_STATUS(cat89_acset_obj(c, gs, 2, gc, 2, &g), CAT89_OK);
    T_STATUS(cat89_acset_mor(c, empty, l, NULL, 0, &left), CAT89_OK);
    T_STATUS(cat89_identity(c, empty, &right), CAT89_OK);
    T_STATUS(cat89_acset_mor(c, l, g, match, 1, &m), CAT89_OK);
    T_STATUS(cat89_rewriting_dpo(c, left, right, m, NULL, &result),
             CAT89_NOT_FOUND);
    T_ASSERT(result.context == NULL);
    T_ASSERT(result.result == NULL);
    cat89_mor_release(c, m);
    cat89_mor_release(c, right);
    cat89_mor_release(c, left);
    cat89_category_release(c);
    cat89_presentation_release(p);
}

int main(void)
{
    T_START();
    replace_edge();
    dangling();
    return T_END() ? 0 : 1;
}
