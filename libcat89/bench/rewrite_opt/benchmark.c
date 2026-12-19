/* Compare the indexed and independent pairwise DPO conflict oracles.
 * Synthetic host of isolated elements: each candidate uses exactly one.
 * The first half delete; the second half preserve. Each pair of halves
 * matches the same element. Expected conflicts = n/2.
 * This intentionally benchmarks admission only, not MILP or application. */
#include <cat89/acset.h>
#include <cat89/rewriting.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

struct counts
{
    size_t pairs;
    unsigned long checksum;
};

static cat89_status record(void *ctx, size_t i, size_t j)
{
    struct counts *c = ctx;
    ++c->pairs;
    c->checksum += ((unsigned long)i + 1UL) * ((unsigned long)j + 1UL);
    return CAT89_OK;
}

static int benchmark(size_t half)
{
    cat89_presentation *schema = NULL;
    cat89_category *c = NULL;
    const cat89_obj *empty;
    const cat89_obj *one;
    const cat89_obj *host;
    cat89_mor *drop = NULL;
    cat89_mor *zero = NULL;
    cat89_mor *keep = NULL;
    cat89_mor **match;
    cat89_rewriting_candidate *cand;
    size_t size;
    size_t i;
    size_t j;
    size_t n = 2 * half;
    struct counts indexed = {0, 0};
    struct counts pairwise = {0, 0};
    clock_t start;
    double t_index;
    double t_pair;
    int independent;
    int ok = 0;
    match = calloc(half, sizeof(*match));
    cand = calloc(n, sizeof(*cand));
    if (!match || !cand ||
        cat89_presentation_new(1, 0, NULL, 0, NULL, NULL, &schema) !=
            CAT89_OK ||
        cat89_acset_category_new(schema, NULL, NULL, 1, NULL, &c, NULL) !=
            CAT89_OK)
    {
        goto done;
    }
    size = 0;
    if (cat89_acset_obj(c, &size, 1, NULL, 0, &empty) != CAT89_OK)
    {
        goto done;
    }
    size = 1;
    if (cat89_acset_obj(c, &size, 1, NULL, 0, &one) != CAT89_OK ||
        cat89_acset_obj(c, &half, 1, NULL, 0, &host) != CAT89_OK ||
        cat89_acset_mor(c, empty, one, NULL, 0, &drop) != CAT89_OK ||
        cat89_identity(c, empty, &zero) != CAT89_OK ||
        cat89_identity(c, one, &keep) != CAT89_OK)
    {
        goto done;
    }
    for (i = 0; i < half; ++i)
    {
        if (cat89_acset_mor(c, one, host, &i, 1, &match[i]) != CAT89_OK)
        {
            goto done;
        }
        cand[i].left = drop;
        cand[i].right = zero;
        cand[i].match = match[i];
        cand[i + half].left = keep;
        cand[i + half].right = keep;
        cand[i + half].match = match[i];
    }
    start = clock();
    if (cat89_rewriting_conflicts(c, host, n, cand, record, &indexed, NULL) !=
        CAT89_OK)
    {
        goto done;
    }
    t_index = (double)(clock() - start) / (double)CLOCKS_PER_SEC;
    start = clock();
    for (i = 0; i < n; ++i)
    {
        for (j = i + 1; j < n; ++j)
        {
            if (cat89_rewriting_parallel_independent(
                    c, &cand[i], &cand[j], NULL, &independent) != CAT89_OK)
            {
                goto done;
            }
            if (!independent)
            {
                if (record(&pairwise, i, j) != CAT89_OK)
                {
                    goto done;
                }
            }
        }
    }
    t_pair = (double)(clock() - start) / (double)CLOCKS_PER_SEC;
    if (indexed.pairs != half || indexed.pairs != pairwise.pairs ||
        indexed.checksum != pairwise.checksum)
    {
        goto done;
    }
    printf("%lu,%lu,%.9f,%.9f,%lu\n", (unsigned long)n,
           (unsigned long)indexed.pairs, t_index, t_pair, indexed.checksum);
    ok = 1;
done:
    if (match)
    {
        for (i = 0; i < half; ++i)
        {
            cat89_mor_release(c, match[i]);
        }
    }
    cat89_mor_release(c, keep);
    cat89_mor_release(c, zero);
    cat89_mor_release(c, drop);
    cat89_category_release(c);
    cat89_presentation_release(schema);
    free(match);
    free(cand);
    return ok;
}

int main(void)
{
    printf("candidates,conflicts,indexed_cpu_s,pairwise_cpu_s,checksum\n");
    return benchmark(16) && benchmark(64) && benchmark(128) ? 0 : 1;
}
