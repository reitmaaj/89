#include "cat89.h"
#include "cat89/optimization.h"
#include "cat89/presentation.h"
#include "cat89/rewriting.h"
#include <cat89/acset.h>
#include <cat89/rewrite_opt.h>
#include <stddef.h>
#ifdef CAT89_TEST_HIGHS
#include <cat89/solver_highs.h>
#endif
#include <test.h>

int cat89_test_failures = 0;

static void test_delete_use(void)
{
    cat89_presentation *schema = NULL;
    cat89_category *c = NULL;
    const cat89_obj *empty;
    const cat89_obj *one;
    const cat89_obj *two;
    const cat89_obj *after;
    size_t remaining;
    cat89_rewriting_candidate bad[2];
    size_t sizes[1] = {0};
    size_t component;
    cat89_mor *left = NULL;
    cat89_mor *right = NULL;
    cat89_mor *keep = NULL;
    cat89_mor *m0 = NULL;
    cat89_mor *m1 = NULL;
    cat89_rewriting_candidate cand[3];
    const double weights[3] = {3.0, 2.0, 4.0};
    double x[3] = {1.0, 1.0, 0.0};
    cat89_opt_problem *p = NULL;
    double value;
    int valid;
#ifdef CAT89_TEST_HIGHS
    cat89_opt_result result;
#endif
    T_STATUS(cat89_presentation_new(1, 0, NULL, 0, NULL, NULL, &schema),
             CAT89_OK);
    T_STATUS(cat89_acset_category_new(schema, NULL, NULL, 1, NULL, &c, NULL),
             CAT89_OK);
    T_STATUS(cat89_acset_obj(c, sizes, 1, NULL, 0, &empty), CAT89_OK);
    sizes[0] = 1;
    T_STATUS(cat89_acset_obj(c, sizes, 1, NULL, 0, &one), CAT89_OK);
    sizes[0] = 2;
    T_STATUS(cat89_acset_obj(c, sizes, 1, NULL, 0, &two), CAT89_OK);
    T_STATUS(cat89_acset_mor(c, empty, one, NULL, 0, &left), CAT89_OK);
    T_STATUS(cat89_identity(c, empty, &right), CAT89_OK);
    T_STATUS(cat89_identity(c, one, &keep), CAT89_OK);
    component = 0;
    T_STATUS(cat89_acset_mor(c, one, two, &component, 1, &m0), CAT89_OK);
    component = 1;
    T_STATUS(cat89_acset_mor(c, one, two, &component, 1, &m1), CAT89_OK);
    cand[0].left = left;
    cand[0].right = right;
    cand[0].match = m0;
    cand[1].left = left;
    cand[1].right = right;
    cand[1].match = m1;
    cand[2].left = keep;
    cand[2].right = keep;
    cand[2].match = m0;
    T_STATUS(cat89_rewriting_check(c, &cand[0], NULL), CAT89_OK);
    T_STATUS(cat89_rewriting_parallel_independent(c, &cand[0], &cand[1], NULL,
                                                  &valid),
             CAT89_OK);
    T_ASSERT(valid);
    T_STATUS(cat89_rewriting_parallel_independent(c, &cand[0], &cand[2], NULL,
                                                  &valid),
             CAT89_OK);
    T_ASSERT(!valid);
    T_STATUS(cat89_rewrite_opt_model(c, 3, cand, weights, 0, NULL, NULL, &p),
             CAT89_OK);
    T_EQ_UL(cat89_opt_row_count(p), 1);
    T_STATUS(cat89_opt_validate(p, x, 3, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(valid && value == 5.0);
    x[2] = 1.0;
    T_STATUS(cat89_opt_validate(p, x, 3, 0.0, &valid, &value), CAT89_OK);
    T_ASSERT(!valid);
#ifdef CAT89_TEST_HIGHS
    T_STATUS(cat89_opt_solve(p, cat89_solver_highs_run, NULL, NULL, x, 3,
                             &result, &value),
             CAT89_OK);
    T_ASSERT(result == CAT89_OPT_OPTIMAL && value > 5.999999 &&
             value < 6.000001);
    T_ASSERT(x[0] < 1e-6 && x[1] > 0.999999 && x[2] > 0.999999);
#endif
    T_STATUS(cat89_rewriting_batch(c, two, 2, cand, NULL, &after), CAT89_OK);
    T_STATUS(cat89_acset_size(c, after, 0, &remaining), CAT89_OK);
    T_EQ_UL(remaining, 0);
    T_STATUS(cat89_acset_size(c, two, 0, &remaining), CAT89_OK);
    T_EQ_UL(remaining, 2);
    T_STATUS(cat89_rewriting_batch(c, two, 2, cand + 1, NULL, &after),
             CAT89_OK);
    T_STATUS(cat89_acset_size(c, after, 0, &remaining), CAT89_OK);
    T_EQ_UL(remaining, 1);
    bad[0] = cand[0];
    bad[1] = cand[2];
    T_STATUS(cat89_rewriting_batch(c, two, 2, bad, NULL, &after), CAT89_DOMAIN);
    T_ASSERT(after == NULL);
    T_STATUS(cat89_rewriting_batch(c, two, 0, NULL, NULL, &after), CAT89_OK);
    T_ASSERT(cat89_obj_same(c, after, two));
    cat89_opt_release(p);
    cat89_mor_release(c, m1);
    cat89_mor_release(c, m0);
    cat89_mor_release(c, keep);
    cat89_mor_release(c, right);
    cat89_mor_release(c, left);
    cat89_category_release(c);
    cat89_presentation_release(schema);
}

struct conflicts
{
    unsigned char seen[16][16];
    size_t count;
};

static cat89_status record_conflict(void *ctx, size_t i, size_t j)
{
    struct conflicts *r = ctx;
    if (i >= j || j >= 16 || r->seen[i][j])
    {
        return CAT89_CALLBACK;
    }
    r->seen[i][j] = 1;
    ++r->count;
    return CAT89_OK;
}

static cat89_status stop_conflict(void *ctx, size_t i, size_t j)
{
    size_t *count = ctx;
    (void)i;
    (void)j;
    ++*count;
    return CAT89_NOT_FOUND;
}

static void test_index(void)
{
    cat89_presentation *schema = NULL;
    cat89_category *c = NULL;
    const cat89_obj *empty;
    const cat89_obj *two;
    const cat89_obj *host;
    const cat89_obj *foreign;
    size_t size = 0;
    size_t pair[2];
    cat89_mor *drop = NULL;
    cat89_mor *zero = NULL;
    cat89_mor *keep = NULL;
    cat89_mor *matches[6];
    cat89_rewriting_candidate cand[12];
    struct conflicts actual = {0};
    size_t i;
    size_t j;
    size_t n = 0;
    size_t stopped = 0;
    size_t expected = 0;
    int independent;
    T_STATUS(cat89_presentation_new(1, 0, NULL, 0, NULL, NULL, &schema),
             CAT89_OK);
    T_STATUS(cat89_acset_category_new(schema, NULL, NULL, 1, NULL, &c, NULL),
             CAT89_OK);
    T_STATUS(cat89_acset_obj(c, &size, 1, NULL, 0, &empty), CAT89_OK);
    size = 2;
    T_STATUS(cat89_acset_obj(c, &size, 1, NULL, 0, &two), CAT89_OK);
    size = 4;
    T_STATUS(cat89_acset_obj(c, &size, 1, NULL, 0, &host), CAT89_OK);
    size = 5;
    T_STATUS(cat89_acset_obj(c, &size, 1, NULL, 0, &foreign), CAT89_OK);
    T_STATUS(cat89_acset_mor(c, empty, two, NULL, 0, &drop), CAT89_OK);
    T_STATUS(cat89_identity(c, empty, &zero), CAT89_OK);
    T_STATUS(cat89_identity(c, two, &keep), CAT89_OK);
    for (i = 0; i < 4; ++i)
    {
        for (j = i + 1; j < 4; ++j)
        {
            pair[0] = i;
            pair[1] = j;
            T_STATUS(cat89_acset_mor(c, two, host, pair, 2, &matches[n]),
                     CAT89_OK);
            cand[2 * n].left = drop;
            cand[2 * n].right = zero;
            cand[2 * n].match = matches[n];
            cand[2 * n + 1].left = keep;
            cand[2 * n + 1].right = keep;
            cand[2 * n + 1].match = matches[n];
            ++n;
        }
    }
    T_EQ_UL(n, 6);
    T_STATUS(cat89_rewriting_conflicts(c, host, 12, cand, record_conflict,
                                       &actual, NULL),
             CAT89_OK);
    for (i = 0; i < 12; ++i)
    {
        for (j = i + 1; j < 12; ++j)
        {
            T_STATUS(cat89_rewriting_parallel_independent(c, &cand[i], &cand[j],
                                                          NULL, &independent),
                     CAT89_OK);
            T_ASSERT(actual.seen[i][j] == (unsigned char)!independent);
            expected += independent ? 0U : 1U;
        }
    }
    T_EQ_UL(actual.count, expected);
    T_ASSERT(expected > 0);
    T_STATUS(cat89_rewriting_conflicts(c, NULL, 12, cand, stop_conflict,
                                       &stopped, NULL),
             CAT89_NOT_FOUND);
    T_EQ_UL(stopped, 1);
    T_STATUS(cat89_rewriting_conflicts(c, foreign, 12, cand, stop_conflict,
                                       &stopped, NULL),
             CAT89_DOMAIN);
    T_EQ_UL(stopped, 1);
    T_STATUS(cat89_rewriting_conflicts(c, host, 0, NULL, stop_conflict,
                                       &stopped, NULL),
             CAT89_OK);
    T_EQ_UL(stopped, 1);
    for (i = 0; i < n; ++i)
    {
        cat89_mor_release(c, matches[i]);
    }
    cat89_mor_release(c, keep);
    cat89_mor_release(c, zero);
    cat89_mor_release(c, drop);
    cat89_category_release(c);
    cat89_presentation_release(schema);
}

int main(void)
{
    T_START();
    test_delete_use();
    test_index();
    return T_END() ? 0 : 1;
}
