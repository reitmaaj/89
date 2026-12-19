#include "cat89.h"
#include "cat89/openopt.h"
#include "cat89/optimization.h"
#include "cat89/presentation.h"
#include "cat89/rewriting.h"
#include <cat89/acset.h>
#include <cat89/networkopt.h>
#include <cat89/polyrel.h>
#include <cat89/rewrite_opt.h>
#include <stdlib.h>
#include <test.h>

int cat89_test_failures = 0;

struct ledger
{
    size_t attempts;
    size_t fail_at;
    size_t live;
};

static int permit(struct ledger *l)
{
    ++l->attempts;
    return l->attempts != l->fail_at;
}

static void *allocate(void *ctx, size_t bytes)
{
    struct ledger *l = ctx;
    void *p;
    if (!permit(l))
    {
        return NULL;
    }
    p = malloc(bytes);
    if (p)
    {
        ++l->live;
    }
    return p;
}

static void *resize(void *ctx, void *old, size_t bytes)
{
    struct ledger *l = ctx;
    void *p;
    int fresh = old == NULL;
    if (!permit(l))
    {
        return NULL;
    }
    p = realloc(old, bytes);
    if (p && fresh)
    {
        ++l->live;
    }
    return p;
}

static void drop(void *ctx, void *p)
{
    struct ledger *l = ctx;
    if (p)
    {
        T_ASSERT(l->live > 0);
        --l->live;
        free(p);
    }
}

static cat89_allocator allocator(struct ledger *l)
{
    cat89_allocator a;
    a.ctx = l;
    a.alloc = allocate;
    a.realloc = resize;
    a.free = drop;
    return a;
}

static cat89_status affine(const cat89_allocator *a, cat89_openopt **out)
{
    const size_t cols[2] = {0, 1};
    const double vals[2] = {2.0, -1.0};
    cat89_polyrel_affine_row rows[2] = {{2, NULL, NULL, 3.0},
                                        {0, NULL, NULL, 1.0}};
    rows[0].columns = cols;
    rows[0].values = vals;
    return cat89_polyrel_affine(2, 2, rows, a, out);
}

static void affine_allocation_sweep(void)
{
    size_t i;
    for (i = 1; i < 128; ++i)
    {
        struct ledger l = {0, 0, 0};
        cat89_allocator a;
        cat89_openopt *r = NULL;
        cat89_status s;
        size_t calls;
        double witness[4] = {2.0, 4.0, 3.0, 1.0};
        double obj;
        int valid;
        a = allocator(&l);
        l.fail_at = i;
        s = affine(&a, &r);
        calls = l.attempts;
        if (s == CAT89_OK)
        {
            T_EQ_UL(cat89_openopt_input_count(r), 2);
            T_EQ_UL(cat89_openopt_output_count(r), 2);
            T_STATUS(cat89_opt_validate(cat89_openopt_problem(r), witness, 4,
                                        0.0, &valid, &obj),
                     CAT89_OK);
            T_ASSERT(valid && obj == 0.0);
        }
        else
        {
            T_STATUS(s, CAT89_NOMEM);
            T_ASSERT(r == NULL);
        }
        cat89_openopt_release(r);
        T_EQ_UL(l.live, 0);
        if (s == CAT89_OK && calls < i)
        {
            break;
        }
    }
    T_ASSERT(i < 128);
}

static void composition_allocation_sweep(void)
{
    cat89_openopt *r = NULL;
    size_t i;
    T_STATUS(affine(NULL, &r), CAT89_OK);
    if (!r)
    {
        return;
    }
    for (i = 1; i < 256; ++i)
    {
        struct ledger l = {0, 0, 0};
        cat89_allocator a;
        cat89_openopt *q = NULL;
        cat89_status s;
        size_t calls;
        double witness[8] = {2.0, 4.0, 3.0, 1.0, 3.0, 1.0, 8.0, 1.0};
        double obj;
        int valid;
        a = allocator(&l);
        l.fail_at = i;
        s = cat89_openopt_compose(r, r, &a, &q);
        calls = l.attempts;
        if (s == CAT89_OK)
        {
            T_EQ_UL(cat89_openopt_output_count(q), 2);
            T_STATUS(cat89_opt_validate(cat89_openopt_problem(q), witness, 8,
                                        0.0, &valid, &obj),
                     CAT89_OK);
            T_ASSERT(valid);
        }
        else
        {
            T_STATUS(s, CAT89_NOMEM);
            T_ASSERT(q == NULL);
        }
        cat89_openopt_release(q);
        T_EQ_UL(l.live, 0);
        if (s == CAT89_OK && calls < i)
        {
            break;
        }
    }
    T_ASSERT(i < 256);
    cat89_openopt_release(r);
}

static void membership_allocation_sweep(void)
{
    cat89_openopt *r = NULL;
    const double x[2] = {2.0, 4.0};
    const double y[2] = {3.0, 1.0};
    const double witness[4] = {2.0, 4.0, 3.0, 1.0};
    size_t i;
    T_STATUS(affine(NULL, &r), CAT89_OK);
    if (!r)
    {
        return;
    }
    for (i = 1; i < 256; ++i)
    {
        struct ledger l = {0, 0, 0};
        cat89_allocator a;
        cat89_opt_problem *p = NULL;
        cat89_status s;
        size_t calls;
        double obj;
        int valid;
        a = allocator(&l);
        l.fail_at = i;
        s = cat89_polyrel_membership(r, x, 2, y, 2, &a, &p);
        calls = l.attempts;
        if (s == CAT89_OK)
        {
            T_EQ_UL(cat89_opt_row_count(p), 6);
            T_STATUS(cat89_opt_validate(p, witness, 4, 0.0, &valid, &obj),
                     CAT89_OK);
            T_ASSERT(valid);
        }
        else
        {
            T_STATUS(s, CAT89_NOMEM);
            T_ASSERT(p == NULL);
        }
        cat89_opt_release(p);
        T_EQ_UL(l.live, 0);
        if (s == CAT89_OK && calls < i)
        {
            break;
        }
    }
    T_ASSERT(i < 256);
    cat89_openopt_release(r);
}

static void assignment_allocation_sweep(void)
{
    const cat89_networkopt_choice choice[4] = {
        {0, 0, 1.0}, {0, 1, 2.0}, {1, 0, 3.0}, {1, 1, 4.0}};
    size_t i;
    for (i = 1; i < 256; ++i)
    {
        struct ledger l = {0, 0, 0};
        cat89_allocator a;
        cat89_opt_problem *p = NULL;
        cat89_status s;
        size_t calls;
        const double x[6] = {1.0, 0.0, 0.0, 1.0, 1.0, 1.0};
        double obj;
        int valid;
        a = allocator(&l);
        l.fail_at = i;
        s = cat89_networkopt_assignment(2, 2, 4, choice, &a, &p);
        calls = l.attempts;
        if (s == CAT89_OK)
        {
            T_EQ_UL(cat89_opt_variable_count(p), 6);
            T_STATUS(cat89_opt_validate(p, x, 6, 0.0, &valid, &obj), CAT89_OK);
            T_ASSERT(valid && obj == 5.0);
        }
        else
        {
            T_STATUS(s, CAT89_NOMEM);
            T_ASSERT(p == NULL);
        }
        cat89_opt_release(p);
        T_EQ_UL(l.live, 0);
        if (s == CAT89_OK && calls < i)
        {
            break;
        }
    }
    T_ASSERT(i < 256);
}

static cat89_status visit(void *ctx, size_t i, size_t j)
{
    size_t *n = ctx;
    T_ASSERT(i == 0 && j == 1);
    ++*n;
    return CAT89_OK;
}

static void conflict_allocation_sweep(void)
{
    cat89_presentation *schema = NULL;
    cat89_category *c = NULL;
    const cat89_obj *empty;
    const cat89_obj *one;
    size_t n = 0;
    cat89_mor *drop_rule = NULL;
    cat89_mor *zero = NULL;
    cat89_mor *keep = NULL;
    cat89_rewriting_candidate candidate[2];
    size_t i;
    T_STATUS(cat89_presentation_new(1, 0, NULL, 0, NULL, NULL, &schema),
             CAT89_OK);
    T_STATUS(cat89_acset_category_new(schema, NULL, NULL, 1, NULL, &c, NULL),
             CAT89_OK);
    T_STATUS(cat89_acset_obj(c, &n, 1, NULL, 0, &empty), CAT89_OK);
    n = 1;
    T_STATUS(cat89_acset_obj(c, &n, 1, NULL, 0, &one), CAT89_OK);
    T_STATUS(cat89_acset_mor(c, empty, one, NULL, 0, &drop_rule), CAT89_OK);
    T_STATUS(cat89_identity(c, empty, &zero), CAT89_OK);
    T_STATUS(cat89_identity(c, one, &keep), CAT89_OK);
    candidate[0].left = drop_rule;
    candidate[0].right = zero;
    candidate[0].match = keep;
    candidate[1].left = keep;
    candidate[1].right = keep;
    candidate[1].match = keep;
    for (i = 1; i < 256; ++i)
    {
        struct ledger l = {0, 0, 0};
        cat89_allocator a;
        cat89_status s;
        size_t calls;
        size_t count = 0;
        a = allocator(&l);
        l.fail_at = i;
        s = cat89_rewriting_conflicts(c, one, 2, candidate, visit, &count, &a);
        calls = l.attempts;
        if (s == CAT89_OK)
        {
            T_EQ_UL(count, 1);
        }
        else
        {
            T_STATUS(s, CAT89_NOMEM);
            T_EQ_UL(count, 0);
        }
        T_EQ_UL(l.live, 0);
        if (s == CAT89_OK && calls < i)
        {
            break;
        }
    }
    T_ASSERT(i < 256);
    cat89_mor_release(c, keep);
    cat89_mor_release(c, zero);
    cat89_mor_release(c, drop_rule);
    cat89_category_release(c);
    cat89_presentation_release(schema);
}

static void empty_models(void)
{
    cat89_openopt *r = NULL;
    cat89_openopt *q = NULL;
    cat89_opt_problem *p = NULL;
    double obj;
    int valid;
    T_STATUS(cat89_polyrel_affine(0, 0, NULL, NULL, &r), CAT89_OK);
    T_STATUS(cat89_openopt_compose(r, r, NULL, &q), CAT89_OK);
    T_STATUS(cat89_polyrel_membership(q, NULL, 0, NULL, 0, NULL, &p), CAT89_OK);
    T_STATUS(cat89_opt_validate(p, NULL, 0, 0.0, &valid, &obj), CAT89_OK);
    T_ASSERT(valid && obj == 0.0);
    cat89_opt_release(p);
    cat89_openopt_release(q);
    cat89_openopt_release(r);
}

int main(void)
{
    T_START();
    affine_allocation_sweep();
    composition_allocation_sweep();
    membership_allocation_sweep();
    assignment_allocation_sweep();
    conflict_allocation_sweep();
    empty_models();
    return T_END() ? 0 : 1;
}
