#include "cat89.h"
#include "cat89/constraint.h"
#include "cat89/presentation.h"
#include <cat89/acset.h>
#include <cat89/acset_query.h>
#include <cat89/solver_native.h>
#include <stddef.h>
#ifdef CAT89_TEST_Z3
#include <cat89/solver_z3.h>
#endif
#include <test.h>

int cat89_test_failures = 0;

static void graph(cat89_constraint_solver solver)
{
    /* Sorts E,V,Color. Generators source,target,color. */
    cat89_presentation_edge edges[3] = {{0, 1}, {0, 1}, {1, 2}};
    cat89_presentation *schema = NULL;
    cat89_category *c = NULL;
    cat89_eq *eq = NULL;
    const cat89_obj *a = NULL;
    const cat89_obj *b = NULL;
    const cat89_obj *bad = NULL;
    const cat89_obj *copy = NULL;
    int fixed[3] = {0, 0, 1};
    size_t fixed_sizes[3] = {0, 0, 2};
    size_t as[3] = {1, 2, 2};
    size_t bs[3] = {2, 3, 2};
    size_t ac[4] = {0, 1, 0, 1};
    size_t bc[7] = {0, 1, 1, 2, 0, 1, 0};
    size_t invalid[4] = {0, 2, 0, 1};
    size_t map[5] = {0, 0, 1, 0, 1};
    size_t wrong[5] = {0, 0, 1, 1, 0};
    cat89_mor *f = NULL;
    cat89_mor *id = NULL;
    cat89_mor *gf = NULL;
    cat89_mor *match = NULL;
    cat89_constraint_result result;
    size_t n;
    int equal;

    T_STATUS(cat89_presentation_new(3, 3, edges, 0, NULL, NULL, &schema),
             CAT89_OK);
    T_STATUS(
        cat89_acset_category_new(schema, fixed, fixed_sizes, 3, NULL, &c, &eq),
        CAT89_OK);
    cat89_presentation_release(schema);
    T_STATUS(cat89_acset_obj(c, as, 3, ac, 4, &a), CAT89_OK);
    T_STATUS(cat89_acset_obj(c, bs, 3, bc, 7, &b), CAT89_OK);
    T_STATUS(cat89_acset_obj(c, as, 3, invalid, 4, &bad), CAT89_DOMAIN);
    T_ASSERT(bad == NULL);
    T_STATUS(cat89_acset_obj(c, as, 3, ac, 4, &copy), CAT89_OK);
    T_ASSERT(!cat89_obj_same(c, a, copy));
    T_STATUS(cat89_acset_apply(c, b, 1, 1, &n), CAT89_OK);
    T_EQ_UL(n, 2);
    T_STATUS(cat89_acset_mor(c, a, b, wrong, 5, &f), CAT89_DOMAIN);
    T_ASSERT(f == NULL);
    T_STATUS(cat89_acset_mor(c, a, b, map, 5, &f), CAT89_OK);
    T_STATUS(cat89_identity(c, b, &id), CAT89_OK);
    T_STATUS(cat89_compose(c, id, f, &gf), CAT89_OK);
    T_STATUS(cat89_mor_equal(eq, f, gf, &equal), CAT89_OK);
    T_ASSERT(equal);
    T_STATUS(cat89_acset_query_match(c, a, b, 1, solver, NULL, NULL, NULL,
                                     &result, &match),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_SAT);
    T_STATUS(cat89_acset_component(c, match, 0, 0, &n), CAT89_OK);
    T_EQ_UL(n, 0);
    cat89_mor_release(c, match);
    T_STATUS(cat89_acset_query_match(c, b, a, 1, solver, NULL, NULL, NULL,
                                     &result, &match),
             CAT89_OK);
    T_ASSERT(result == CAT89_CONSTRAINT_UNSAT);
    T_ASSERT(match == NULL);
    cat89_mor_release(c, gf);
    cat89_mor_release(c, id);
    cat89_mor_release(c, f);
    cat89_eq_release(eq);
    cat89_category_release(c);
}

static void equations(void)
{
    cat89_presentation_edge edge = {0, 0};
    static size_t path[2] = {0, 0};
    cat89_presentation_equation equation = {{0, 2, path}, {0, 0, NULL}};
    cat89_presentation *p = NULL;
    cat89_category *c = NULL;
    const cat89_obj *obj = NULL;
    size_t sizes[1] = {3};
    size_t valid[3] = {1, 0, 2};
    size_t bad[3] = {1, 2, 0};

    T_STATUS(cat89_presentation_new(1, 1, &edge, 1, &equation, NULL, &p),
             CAT89_OK);
    T_STATUS(cat89_acset_category_new(p, NULL, NULL, 1, NULL, &c, NULL),
             CAT89_OK);
    T_STATUS(cat89_acset_obj(c, sizes, 1, valid, 3, &obj), CAT89_OK);
    T_STATUS(cat89_acset_obj(c, sizes, 1, bad, 3, &obj), CAT89_DOMAIN);
    T_ASSERT(obj == NULL);
    cat89_category_release(c);
    cat89_presentation_release(p);
}

int main(void)
{
    T_START();
    graph(cat89_solver_native_run);
#ifdef CAT89_TEST_Z3
    graph(cat89_solver_z3_run);
#endif
    equations();
    return T_END() ? 0 : 1;
}
