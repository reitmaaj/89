#include "cat89.h"
#include "cat89/openopt.h"
#include "cat89/optimization.h"
#include <cat89/polyrel.h>
#include <stddef.h>
#ifdef CAT89_TEST_HIGHS
#include <cat89/solver_highs.h>
#endif
#include <test.h>

int cat89_test_failures = 0;

static void test_affine_compose(void)
{
    size_t col = 0;
    double a = 2.0;
    double b = 3.0;
    cat89_polyrel_affine_row fr = {1, NULL, NULL, 1.0};
    cat89_polyrel_affine_row gr = {1, NULL, NULL, 4.0};
    cat89_openopt *f = NULL;
    cat89_openopt *g = NULL;
    cat89_openopt *h = NULL;
    cat89_openopt *id = NULL;
    cat89_openopt *tensor = NULL;
    cat89_opt_problem *p = NULL;
    double x = 2.0;
    double y = 19.0;
    double witness[4] = {2.0, 5.0, 5.0, 19.0};
    double value;
    int valid;
#ifdef CAT89_TEST_HIGHS
    cat89_opt_result result;
#endif
    fr.columns = &col;
    fr.values = &a;
    gr.columns = &col;
    gr.values = &b;
    T_STATUS(cat89_polyrel_affine(1, 1, &fr, NULL, &f), CAT89_OK);
    T_STATUS(cat89_polyrel_affine(1, 1, &gr, NULL, &g), CAT89_OK);
    T_STATUS(cat89_openopt_compose(g, f, NULL, &h), CAT89_OK);
    T_EQ_UL(cat89_openopt_input_count(h), 1);
    T_EQ_UL(cat89_openopt_output_count(h), 1);
    T_EQ_UL(cat89_openopt_outputs(h)[0], 3);
    T_STATUS(cat89_polyrel_membership(h, &x, 1, &y, 1, NULL, &p), CAT89_OK);
    T_STATUS(cat89_opt_validate(p, witness, 4, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == 0.0);
    witness[3] = 18.0;
    T_STATUS(cat89_opt_validate(p, witness, 4, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
#ifdef CAT89_TEST_HIGHS
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL, witness, 4,
                             &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL);
#endif
    cat89_opt_release(p);
    p = NULL;
    y = 18.0;
    T_STATUS(cat89_polyrel_membership(h, &x, 1, &y, 1, NULL, &p), CAT89_OK);
#ifdef CAT89_TEST_HIGHS
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL, witness, 4,
                             &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_INFEASIBLE);
#endif
    cat89_opt_release(p);
    T_STATUS(cat89_openopt_identity(1, CAT89_OPT_MINIMIZE, NULL, &id),
             CAT89_OK);
    T_STATUS(cat89_openopt_tensor(f, id, NULL, &tensor), CAT89_OK);
    T_EQ_UL(cat89_openopt_input_count(tensor), 2);
    T_EQ_UL(cat89_openopt_output_count(tensor), 2);
    T_EQ_UL(cat89_openopt_inputs(tensor)[1], 2);
    T_EQ_UL(cat89_openopt_outputs(tensor)[1], 2);
    cat89_openopt_release(tensor);
    cat89_openopt_release(id);
    cat89_openopt_release(h);
    cat89_openopt_release(g);
    cat89_openopt_release(f);
}

static void test_empty_and_repeated_ports(void)
{
    cat89_openopt *id = NULL;
    cat89_openopt *empty = NULL;
    cat89_openopt *p = NULL;
    cat89_opt_problem *q = NULL;
    double x = 2.0;
    double y = 3.0;
    double value;
    int valid;
    T_STATUS(cat89_openopt_identity(0, CAT89_OPT_MINIMIZE, NULL, &empty),
             CAT89_OK);
    T_STATUS(cat89_openopt_identity(1, CAT89_OPT_MINIMIZE, NULL, &id),
             CAT89_OK);
    T_STATUS(cat89_openopt_compose(id, empty, NULL, &p), CAT89_DOMAIN);
    T_ASSERT(p == NULL);
    T_STATUS(cat89_openopt_tensor(empty, id, NULL, &p), CAT89_OK);
    T_STATUS(cat89_polyrel_membership(p, &x, 1, &y, 1, NULL, &q), CAT89_OK);
    T_STATUS(cat89_opt_validate(q, &x, 1, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
    cat89_opt_release(q);
    cat89_openopt_release(p);
    cat89_openopt_release(id);
    cat89_openopt_release(empty);
}

static void test_category(void)
{
    cat89_category *c = NULL;
    cat89_category *linear = NULL;
    const cat89_obj *a;
    const cat89_obj *b;
    const cat89_obj *foreign;
    const cat89_obj *domain;
    const cat89_obj *codomain;
    cat89_mor *f = NULL;
    cat89_mor *id = NULL;
    cat89_mor *g = NULL;
    cat89_mor *sum = NULL;
    cat89_mor *bad = NULL;
    cat89_opt_problem *p = NULL;
    size_t col = 0;
    size_t dimension;
    double factor = 2.0;
    double x = 3.0;
    double y = 7.0;
    double witness[3] = {3.0, 7.0, 7.0};
    double value;
    int valid;
    cat89_polyrel_affine_row r = {1, NULL, NULL, 1.0};
    r.columns = &col;
    r.values = &factor;
    T_STATUS(cat89_polyrel_category_new(CAT89_POLYREL_AFFINE, NULL, &c),
             CAT89_OK);
    T_STATUS(cat89_polyrel_category_new(CAT89_POLYREL_LINEAR, NULL, &linear),
             CAT89_OK);
    T_STATUS(cat89_polyrel_obj(c, 1, &a), CAT89_OK);
    T_STATUS(cat89_polyrel_obj(c, 2, &b), CAT89_OK);
    T_STATUS(cat89_polyrel_obj(linear, 1, &foreign), CAT89_OK);
    T_ASSERT(!cat89_owns_obj(c, foreign));
    T_STATUS(cat89_polyrel_map(linear, foreign, foreign, &r, 1, &bad),
             CAT89_DOMAIN);
    T_ASSERT(bad == NULL);
    T_STATUS(cat89_polyrel_map(c, a, a, &r, 1, &f), CAT89_OK);
    T_STATUS(cat89_identity(c, a, &id), CAT89_OK);
    T_STATUS(cat89_compose(c, id, f, &g), CAT89_OK);
    T_STATUS(cat89_dom(c, g, &domain), CAT89_OK);
    T_STATUS(cat89_cod(c, g, &codomain), CAT89_OK);
    T_ASSERT(cat89_obj_same(c, domain, a) && cat89_obj_same(c, codomain, a));
    T_STATUS(cat89_polyrel_membership(cat89_polyrel_graph(c, g), &x, 1, &y, 1,
                                      NULL, &p),
             CAT89_OK);
    T_STATUS(cat89_opt_validate(p, witness, 3, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_polyrel_direct_sum(c, f, id, &sum), CAT89_OK);
    T_STATUS(cat89_dom(c, sum, &domain), CAT89_OK);
    T_ASSERT(cat89_obj_same(c, domain, b));
    T_STATUS(cat89_polyrel_dimension(c, domain, &dimension), CAT89_OK);
    T_EQ_UL(dimension, 2);
    T_ASSERT(cat89_polyrel_graph(linear, f) == NULL);
    cat89_opt_release(p);
    cat89_mor_release(c, f);
    cat89_mor_release(c, id);
    cat89_mor_release(c, g);
    cat89_mor_release(c, sum);
    cat89_category_release(c);
    cat89_category_release(linear);
}

int main(void)
{
    T_START();
    test_affine_compose();
    test_empty_and_repeated_ports();
    test_category();
    return T_END() ? 0 : 1;
}
