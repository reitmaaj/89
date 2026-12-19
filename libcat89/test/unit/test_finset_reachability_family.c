#include "cat89.h"
#include <cat89/finset.h>
#include <cat89/finset_reachability.h>
#include <stddef.h>
#include <test.h>

#define N 5
#define M 8
#define F 3
#define INF ((size_t)-1)

int cat89_test_failures = 0;

static cat89_mor *map(cat89_category *c, size_t n, size_t m,
                      const size_t *values)
{
    const cat89_obj *a = NULL, *b = NULL;
    cat89_mor *f = NULL;
    T_STATUS(cat89_finset_obj(c, n, &a), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, m, &b), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, a, b, values, n, &f), CAT89_OK);
    return f;
}

/* Independent synchronous distance relaxation. */
static void reference(const size_t *s, const size_t *t, const size_t *seed,
                      const size_t *enabled, size_t *distance)
{
    size_t i, j, pass, next[N];
    for (i = 0; i < N; ++i)
    {
        distance[i] = seed[i] ? 0 : INF;
    }
    for (pass = 0; pass < N; ++pass)
    {
        for (i = 0; i < N; ++i)
        {
            next[i] = distance[i];
        }
        for (j = 0; j < M; ++j)
        {
            if (enabled[j] && distance[t[j]] != INF &&
                distance[t[j]] + 1 < next[s[j]])
            {
                next[s[j]] = distance[t[j]] + 1;
            }
        }
        for (i = 0; i < N; ++i)
        {
            distance[i] = next[i];
        }
    }
}

static void check_family(void)
{
    cat89_category *c = NULL, *foreign = NULL;
    cat89_finset_reachability *family = NULL, *product = NULL, *bad = NULL;
    const cat89_obj *f = NULL, *foreign_f = NULL, *huge = NULL;
    cat89_mor *s, *t, *ps, *pt, *seed, *mask, *lifted, *wrong;
    size_t sm[M] = {0, 1, 2, 3, 0, 1, 1, 4};
    size_t tm[M] = {1, 2, 3, 4, 4, 0, 1, 4};
    size_t sp[F * M], tp[F * M], op[F * M];
    size_t seeds[F * N], enabled[M], actual[F * N], explicit_result[F * N];
    size_t expected[N], i, j, epoch;
    unsigned long rng = 7UL;

    T_STATUS(cat89_finset_category_new(NULL, &c, NULL), CAT89_OK);
    T_STATUS(cat89_finset_category_new(NULL, &foreign, NULL), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, F, &f), CAT89_OK);
    T_STATUS(cat89_finset_obj(foreign, F, &foreign_f), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, (size_t)-1, &huge), CAT89_OK);
    s = map(c, M, N, sm);
    t = map(c, M, N, tm);
    for (i = 0; i < F; ++i)
    {
        for (j = 0; j < M; ++j)
        {
            sp[i * M + j] = i * N + sm[j];
            tp[i * M + j] = i * N + tm[j];
        }
        for (j = 0; j < N; ++j)
        {
            seeds[i * N + j] = j == i + 1 ? 1U : 0U;
        }
    }
    ps = map(c, F * M, F * N, sp);
    pt = map(c, F * M, F * N, tp);
    for (j = 0; j < M; ++j)
    {
        enabled[j] = j < 4 ? 1U : 0U;
    }
    T_STATUS(
        cat89_finset_reachability_new_family(c, foreign_f, s, t, NULL, &bad),
        CAT89_INVALID);
    T_ASSERT(bad == NULL);
    T_STATUS(cat89_finset_reachability_new_family(c, huge, s, t, NULL, &bad),
             CAT89_NOMEM);
    T_ASSERT(bad == NULL);
    T_STATUS(cat89_finset_reachability_new_family(c, f, s, t, NULL, &family),
             CAT89_OK);
    T_STATUS(cat89_finset_reachability_new(c, ps, pt, NULL, &product),
             CAT89_OK);
    for (epoch = 0; epoch < 128; ++epoch)
    {
        rng = (1664525UL * rng + 1013904223UL) & 0xffffffffUL;
        j = (size_t)(rng % M);
        if (epoch % 4 == 1)
        {
            enabled[j] = 1;
        }
        else if (epoch % 4 == 2)
        {
            enabled[j] = 0;
        }
        if (epoch % 7 == 0)
        {
            i = (epoch / 7) % F;
            for (j = 0; j < N; ++j)
            {
                seeds[i * N + j] = (j == (epoch / 7) % N) ? 1U : 0U;
            }
        }
        for (i = 0; i < F * M; ++i)
        {
            op[i] = enabled[i % M];
        }
        seed = map(c, F * N, 2, seeds);
        mask = map(c, M, 2, enabled);
        lifted = map(c, F * M, 2, op);
        wrong = map(c, N, 2, seeds);
        T_STATUS(cat89_finset_reachability_update(family, wrong, mask, actual,
                                                  F * N),
                 CAT89_DOMAIN);
        T_STATUS(
            cat89_finset_reachability_update(family, seed, mask, actual, F * N),
            CAT89_OK);
        T_STATUS(cat89_finset_reachability_update(product, seed, lifted,
                                                  explicit_result, F * N),
                 CAT89_OK);
        for (i = 0; i < F; ++i)
        {
            reference(sm, tm, seeds + i * N, enabled, expected);
            for (j = 0; j < N; ++j)
            {
                T_EQ_UL(actual[i * N + j], expected[j]);
                T_EQ_UL(actual[i * N + j], explicit_result[i * N + j]);
            }
        }
        cat89_mor_release(c, wrong);
        cat89_mor_release(c, seed);
        cat89_mor_release(c, mask);
        cat89_mor_release(c, lifted);
    }
    cat89_finset_reachability_release(product);
    cat89_finset_reachability_release(family);
    cat89_mor_release(c, ps);
    cat89_mor_release(c, pt);
    cat89_mor_release(c, s);
    cat89_mor_release(c, t);
    cat89_category_release(foreign);
    cat89_category_release(c);
}

static void check_empty(size_t families, size_t vertices)
{
    cat89_category *c = NULL;
    cat89_finset_reachability *r = NULL;
    const cat89_obj *f = NULL;
    cat89_mor *s, *t, *seed, *mask;
    T_STATUS(cat89_finset_category_new(NULL, &c, NULL), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, families, &f), CAT89_OK);
    s = map(c, 0, vertices, NULL);
    t = map(c, 0, vertices, NULL);
    seed = map(c, 0, 2, NULL);
    mask = map(c, 0, 2, NULL);
    T_STATUS(cat89_finset_reachability_new_family(c, f, s, t, NULL, &r),
             CAT89_OK);
    T_STATUS(cat89_finset_reachability_update(r, seed, mask, NULL, 0),
             CAT89_OK);
    T_STATUS(cat89_finset_reachability_update(r, seed, mask, NULL, 0),
             CAT89_OK);
    cat89_finset_reachability_release(r);
    cat89_mor_release(c, seed);
    cat89_mor_release(c, mask);
    cat89_mor_release(c, s);
    cat89_mor_release(c, t);
    cat89_category_release(c);
}

int main(void)
{
    T_START();
    check_family();
    check_empty(0, 5);
    check_empty(3, 0);
    check_empty(0, 0);
    return T_END() ? 0 : 1;
}
