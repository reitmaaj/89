#include <cat89/ordinal_query.h>
#include <test.h>

int cat89_test_failures = 0;

static void test_rows(void)
{
    size_t domains[] = {2, 3, 2};
    size_t mask[] = {0, 1, 0};
    size_t fixed[] = {0, 2, 0};
    size_t expected[] = {0, 2, 0, 0, 2, 1, 1, 2, 0, 1, 2, 1};
    size_t output[12];
    size_t n = 0;
    size_t i;

    T_STATUS(cat89_query_rows(domains, 3, mask, fixed, 4, NULL, 0,
                              &n), CAT89_OK);
    T_EQ_UL(n, 4);
    T_STATUS(cat89_query_rows(domains, 3, mask, fixed, 4, output, 12,
                              &n), CAT89_OK);
    for (i = 0; i < 12; ++i)
    {
        T_EQ_UL(output[i], expected[i]);
    }
    T_STATUS(cat89_query_rows(domains, 3, NULL, NULL, 4, NULL, 0,
                              &n), CAT89_NOT_FOUND);
    T_STATUS(cat89_query_rows(domains, 3, mask, fixed, 4, output, 11,
                              &n), CAT89_INVALID);
    fixed[1] = 3;
    T_STATUS(cat89_query_rows(domains, 3, mask, fixed, 4, NULL, 0,
                              &n), CAT89_DOMAIN);
    domains[1] = 0;
    T_STATUS(cat89_query_rows(domains, 3, NULL, NULL, 0, NULL, 0,
                              &n), CAT89_OK);
    T_EQ_UL(n, 0);
    T_STATUS(cat89_query_rows(NULL, 0, NULL, NULL, 1, NULL, 0,
                              &n), CAT89_OK);
    T_EQ_UL(n, 1);
    T_STATUS(cat89_query_rows(NULL, 0, NULL, NULL, 0, NULL, 0,
                              &n), CAT89_NOT_FOUND);
}

static void test_choose(void)
{
    size_t domains[] = {2, 3, 5};
    size_t masks[] = {1, 1, 0, 0, 0, 1, 1, 0, 1};
    size_t remaining[] = {1, 1, 1};
    size_t bound[] = {0, 0, 0};
    size_t choice = 99;

    T_STATUS(cat89_query_choose(domains, 3, masks, 3, remaining,
                                bound, &choice), CAT89_OK);
    T_EQ_UL(choice, 1);
    bound[0] = 1;
    T_STATUS(cat89_query_choose(domains, 3, masks, 3, remaining,
                                bound, &choice), CAT89_OK);
    T_EQ_UL(choice, 0);
    remaining[0] = 0;
    T_STATUS(cat89_query_choose(domains, 3, masks, 3, remaining,
                                bound, &choice), CAT89_OK);
    T_EQ_UL(choice, 1);
    remaining[1] = 0;
    remaining[2] = 0;
    T_STATUS(cat89_query_choose(domains, 3, masks, 3, remaining,
                                bound, &choice), CAT89_NOT_FOUND);
}

static void test_index(void)
{
    /* Distinct keys (0,0) and (1,33) collide under the hash.
     * Disabled row 1 cannot be part of a witness chain. */
    size_t keys[] = {0, 0, 0, 0, 1, 33, 0, 0, 2, 3};
    size_t enabled[] = {1, 0, 1, 1, 1};
    size_t probes[] = {0, 0, 1, 33, 0, 0, 9, 9, 2, 3};
    size_t mask[] = {1, 1, 1, 1, 0};
    size_t heads[5];
    size_t reps[5];
    size_t owners[5];
    size_t witnesses[5];
    size_t expected_owners[] = {0, 0, 1, 2, 2};
    size_t expected_witnesses[] = {0, 3, 2, 0, 3};
    size_t row = 0;
    size_t next = 0;
    size_t n = 0;
    size_t total = 0;
    cat89_query_index *index = NULL;
    cat89_status status;

    status = cat89_query_index_new(keys, 5, 2, enabled, NULL, &index);
    T_STATUS(status, CAT89_OK);
    if (status != CAT89_OK)
    {
        return;
    }
    /* Index owns its keys. */
    keys[0] = 9;
    status = cat89_query_probe(index, probes, 5, mask, heads);
    T_STATUS(status, CAT89_OK);
    if (status != CAT89_OK)
    {
        cat89_query_index_release(index);
        return;
    }
    T_EQ_UL(heads[0], 0);
    T_EQ_UL(heads[1], 2);
    T_EQ_UL(heads[2], 0);
    T_EQ_UL(heads[3], 5);
    T_EQ_UL(heads[4], 5);
    while (row != 5)
    {
        status = cat89_query_pairs(index, heads, 5, &row, &next, 1,
                                   owners, witnesses, &n);
        T_STATUS(status, CAT89_OK);
        if (status != CAT89_OK)
        {
            cat89_query_index_release(index);
            return;
        }
        if (n != 0 && total < 5)
        {
            T_EQ_UL(owners[0], expected_owners[total]);
            T_EQ_UL(witnesses[0], expected_witnesses[total]);
        }
        total += n;
    }
    T_EQ_UL(total, 5);
    T_EQ_UL(next, 0);
    cat89_query_index_release(index);
    keys[0] = 0;
    T_STATUS(cat89_query_distinct(keys, 5, 2, NULL, reps, owners, &n),
             CAT89_OK);
    T_EQ_UL(n, 3);
    T_EQ_UL(reps[0], 0);
    T_EQ_UL(reps[1], 2);
    T_EQ_UL(reps[2], 4);
    T_EQ_UL(owners[1], 0);
    T_EQ_UL(owners[2], 1);
    T_EQ_UL(owners[3], 0);
    T_EQ_UL(owners[4], 2);
    T_STATUS(cat89_query_distinct(NULL, 5, 0, NULL, reps, owners, &n),
             CAT89_OK);
    T_EQ_UL(n, 1);
    T_EQ_UL(owners[4], 0);
    T_STATUS(cat89_query_index_new(NULL, 0, 0, NULL, NULL, &index),
             CAT89_OK);
    T_STATUS(cat89_query_probe(index, NULL, 5, NULL, heads), CAT89_OK);
    T_EQ_UL(heads[4], 0);
    cat89_query_index_release(index);
}

int main(void)
{
    T_START();
    test_rows();
    test_choose();
    test_index();
    return T_END() ? 0 : 1;
}
