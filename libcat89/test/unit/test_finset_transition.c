#include <cat89/finset_transition.h>
#include <cat89/extension.h>
#include <test.h>

#include <stdlib.h>

int cat89_test_failures = 0;

typedef struct fault_allocator
{
    size_t calls;
    size_t fail;
    size_t live;
} fault_allocator;

static void *fault_alloc(void *ctx, size_t size)
{
    fault_allocator *f = ctx;
    void *p;

    ++f->calls;
    if (f->calls == f->fail)
    {
        return NULL;
    }
    p = malloc(size);
    if (p != NULL)
    {
        ++f->live;
    }
    return p;
}

static void *fault_realloc(void *ctx, void *p, size_t size)
{
    fault_allocator *f = ctx;

    if (p == NULL)
    {
        return fault_alloc(ctx, size);
    }
    ++f->calls;
    if (f->calls == f->fail)
    {
        return NULL;
    }
    return realloc(p, size);
}

static void fault_free(void *ctx, void *p)
{
    fault_allocator *f = ctx;

    if (p != NULL)
    {
        --f->live;
        free(p);
    }
}

static void test_family(void)
{
    cat89_category *c = NULL;
    cat89_category *other = NULL;
    const cat89_obj *two = NULL;
    const cat89_obj *three = NULL;
    const cat89_obj *zero = NULL;
    const cat89_obj *foreign_obj = NULL;
    cat89_mor *before[3] = {NULL, NULL, NULL};
    cat89_mor *after[3] = {NULL, NULL, NULL};
    cat89_mor *foreign = NULL;
    cat89_finset_write writes[3] = {{1, 0, 0}, {0, 1, 2}, {0, 0, 1}};
    size_t first[2] = {0, 1};
    size_t second[3] = {1, 0, 1};
    size_t result[3];
    size_t i;
    fault_allocator fault = {0, 0, 0};
    cat89_allocator allocator;

    allocator.ctx = &fault;
    allocator.alloc = fault_alloc;
    allocator.realloc = fault_realloc;
    allocator.free = fault_free;

    T_STATUS(cat89_finset_category_new(NULL, &c, NULL), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 2, &two), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 3, &three), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 0, &zero), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, two, three, first, 2, &before[0]), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, three, two, second, 3, &before[1]), CAT89_OK);
    T_STATUS(cat89_finset_mor(c, zero, zero, NULL, 0, &before[2]), CAT89_OK);
    T_STATUS(cat89_finset_transition_apply(c, before, 3, writes, 3, NULL,
                                          after), CAT89_OK);
    T_STATUS(cat89_finset_copy(c, after[0], result, 2), CAT89_OK);
    T_EQ_UL(result[0], 1);
    T_EQ_UL(result[1], 2);
    T_STATUS(cat89_finset_copy(c, after[1], result, 3), CAT89_OK);
    T_EQ_UL(result[0], 0);
    T_EQ_UL(result[1], 0);
    T_EQ_UL(result[2], 1);
    T_ASSERT(after[2] == before[2]);
    T_STATUS(cat89_finset_copy(c, before[0], result, 2), CAT89_OK);
    T_EQ_UL(result[0], 0);
    T_EQ_UL(result[1], 1);
    for (i = 0; i < 3; ++i)
    {
        cat89_mor_release(c, after[i]);
    }
    /* Every scratch allocation can fail after earlier maps were built. */
    for (i = 1; i <= 3; ++i)
    {
        fault.calls = 0;
        fault.fail = i;
        T_STATUS(cat89_finset_transition_apply(c, before, 3, writes, 3,
                                              &allocator, after), CAT89_NOMEM);
        T_ASSERT(after[0] == NULL && after[1] == NULL && after[2] == NULL);
        T_EQ_UL(fault.live, 0);
    }
    writes[2] = writes[1];
    T_STATUS(cat89_finset_transition_apply(c, before, 3, writes, 3, NULL,
                                          after), CAT89_NOT_FOUND);
    T_ASSERT(after[0] == NULL && after[1] == NULL && after[2] == NULL);
    writes[2].cell = 0;
    writes[0].value = 2; /* invalid value in later map */
    T_STATUS(cat89_finset_transition_apply(c, before, 3, writes, 3, NULL,
                                          after), CAT89_DOMAIN);
    T_ASSERT(after[0] == NULL && after[1] == NULL && after[2] == NULL);
    writes[0].value = 0;
    writes[0].field = 3;
    T_STATUS(cat89_finset_transition_apply(c, before, 3, writes, 3, NULL,
                                          after), CAT89_DOMAIN);
    writes[0].field = 1;
    writes[0].cell = 3;
    T_STATUS(cat89_finset_transition_apply(c, before, 3, writes, 3, NULL,
                                          after), CAT89_DOMAIN);
    T_STATUS(cat89_finset_transition_apply(c, before, 3, NULL, 0, NULL,
                                          after), CAT89_OK);
    for (i = 0; i < 3; ++i)
    {
        T_ASSERT(after[i] == before[i]);
        cat89_mor_release(c, after[i]);
    }
    T_STATUS(cat89_finset_transition_apply(c, NULL, 0, NULL, 0, NULL,
                                          NULL), CAT89_OK);

    T_STATUS(cat89_finset_category_new(NULL, &other, NULL), CAT89_OK);
    T_STATUS(cat89_finset_obj(other, 2, &foreign_obj), CAT89_OK);
    T_STATUS(cat89_identity(other, foreign_obj, &foreign), CAT89_OK);
    T_STATUS(cat89_finset_transition_apply(c, &foreign, 1, NULL, 0, NULL,
                                          after), CAT89_INVALID);
    T_ASSERT(after[0] == NULL);
    cat89_mor_release(other, foreign);
    cat89_category_release(other);
    for (i = 0; i < 3; ++i)
    {
        cat89_mor_release(c, before[i]);
    }
    cat89_category_release(c);
}

int main(void)
{
    T_START();
    test_family();
    return T_END() ? 0 : 1;
}
