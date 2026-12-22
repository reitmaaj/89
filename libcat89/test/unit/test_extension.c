#include "cat89.h"
#include <cat89/extension.h>
#include <limits.h>
#include <stddef.h>
#include <test.h>

int cat89_test_failures = 0;

static const char token_a = 0;
static const char token_b = 0;

static cat89_status endpoint(void *ctx, const cat89_mor *m,
                             const cat89_obj **out)
{
    (void)ctx;
    (void)m;
    *out = NULL;
    return CAT89_INVALID;
}

static cat89_status identity(void *ctx, const cat89_obj *o, cat89_mor **out)
{
    (void)ctx;
    (void)o;
    *out = NULL;
    return CAT89_INVALID;
}

static cat89_status compose(void *ctx, const cat89_mor *g, const cat89_mor *f,
                            cat89_mor **out)
{
    (void)g;
    (void)f;
    return identity(ctx, NULL, out);
}

static int same(void *ctx, const cat89_obj *a, const cat89_obj *b)
{
    (void)ctx;
    (void)a;
    (void)b;
    return 0;
}

static int owns_obj(void *ctx, const cat89_obj *o)
{
    return same(ctx, o, o);
}

static int owns_mor(void *ctx, const cat89_mor *m)
{
    (void)ctx;
    (void)m;
    return 0;
}

static cat89_status retain(void *ctx, cat89_mor *m)
{
    (void)ctx;
    (void)m;
    return CAT89_INVALID;
}

static void release(void *ctx, cat89_mor *m)
{
    (void)ctx;
    (void)m;
}

static void destroy(void *ctx)
{
    if (ctx != NULL)
    {
        int *count = ctx;
        ++*count;
    }
}

static const cat89_category_ops ops = {endpoint, endpoint, identity, compose,
                                       same,     retain,   release,  owns_obj,
                                       owns_mor, destroy};

static void test_tokens(void)
{
    cat89_category *a = NULL;
    cat89_category *b = NULL;
    cat89_category *plain = NULL;
    void *ctx = NULL;
    int x = 0;
    int y = 0;

    T_STATUS(cat89_extension_category_new(&ops, &x, &token_a, NULL, &a),
             CAT89_OK);
    T_STATUS(cat89_extension_category_new(&ops, &y, &token_a, NULL, &b),
             CAT89_OK);
    T_STATUS(cat89_category_new(&ops, NULL, NULL, &plain), CAT89_OK);
    T_STATUS(cat89_extension_category_context(a, &token_a, &ctx), CAT89_OK);
    T_ASSERT(ctx == &x);
    T_STATUS(cat89_extension_category_context(b, &token_a, &ctx), CAT89_OK);
    T_ASSERT(ctx == &y);
    T_STATUS(cat89_extension_category_context(a, &token_b, &ctx), CAT89_DOMAIN);
    T_ASSERT(ctx == NULL);
    ctx = &x;
    T_STATUS(cat89_extension_category_context(plain, &token_a, &ctx),
             CAT89_DOMAIN);
    T_ASSERT(ctx == NULL);
    T_STATUS(cat89_extension_category_context(a, NULL, &ctx), CAT89_INVALID);
    T_STATUS(cat89_extension_category_context(NULL, &token_a, &ctx),
             CAT89_INVALID);
    T_STATUS(cat89_extension_category_context(a, &token_a, NULL),
             CAT89_INVALID);
    T_STATUS(cat89_category_retain(a), CAT89_OK);
    cat89_category_release(a);
    T_EQ_UL(x, 0);
    cat89_category_release(a);
    cat89_category_release(b);
    cat89_category_release(plain);
    T_EQ_UL(x, 1);
    T_EQ_UL(y, 1);
}

static void test_invalid_and_null_context(void)
{
    cat89_category *c = NULL;
    int count = 0;
    void *ctx = &count;

    T_STATUS(cat89_extension_category_new(&ops, &count, NULL, NULL, &c),
             CAT89_INVALID);
    T_ASSERT(c == NULL);
    T_STATUS(cat89_extension_category_new(NULL, &count, &token_a, NULL, &c),
             CAT89_INVALID);
    T_ASSERT(c == NULL);
    T_STATUS(cat89_extension_category_new(&ops, &count, &token_a, NULL, NULL),
             CAT89_INVALID);
    T_EQ_UL(count, 0);
    T_STATUS(cat89_extension_category_new(&ops, NULL, &token_a, NULL, &c),
             CAT89_OK);
    T_STATUS(cat89_extension_category_context(c, &token_a, &ctx), CAT89_OK);
    T_ASSERT(ctx == NULL);
    cat89_category_release(c);
}

static void test_storage(void)
{
    cat89_extension_vec vec;
    unsigned long refs = 1;
    size_t result = 123;
    size_t i;
    size_t *value;

    T_STATUS(cat89_extension_ref_inc(&refs), CAT89_OK);
    T_EQ_UL(refs, 2);
    T_ASSERT(!cat89_extension_ref_dec(&refs));
    T_ASSERT(cat89_extension_ref_dec(&refs));
    T_STATUS(cat89_extension_ref_inc(&refs), CAT89_INVALID);
    T_ASSERT(!cat89_extension_ref_dec(&refs));
    refs = ULONG_MAX;
    T_STATUS(cat89_extension_ref_inc(&refs), CAT89_INVALID);
    T_EQ_UL(refs, ULONG_MAX);

    T_STATUS(cat89_extension_size_add((size_t)-1, 1, &result), CAT89_NOMEM);
    T_EQ_UL(result, 123);
    T_STATUS(cat89_extension_size_mul((size_t)-1, 2, &result), CAT89_NOMEM);
    T_EQ_UL(result, 123);
    T_STATUS(cat89_extension_size_add(3, 5, &result), CAT89_OK);
    T_EQ_UL(result, 8);
    T_STATUS(cat89_extension_size_mul(3, 5, &result), CAT89_OK);
    T_EQ_UL(result, 15);
    T_STATUS(cat89_extension_size_add(0, 0, NULL), CAT89_INVALID);

    cat89_extension_vec_init(&vec, sizeof(size_t));
    T_ASSERT(cat89_extension_vec_at(&vec, 0) == NULL);
    for (i = 0; i < 64; ++i)
    {
        T_STATUS(cat89_extension_vec_push(&vec, NULL, &i), CAT89_OK);
    }
    T_EQ_UL(vec.len, 64);
    for (i = 0; i < 64; ++i)
    {
        value = cat89_extension_vec_at(&vec, i);
        T_ASSERT(value != NULL);
        if (value != NULL)
        {
            T_EQ_UL(*value, i);
        }
    }
    T_ASSERT(cat89_extension_vec_at(&vec, 64) == NULL);
    T_STATUS(cat89_extension_vec_push(&vec, NULL, NULL), CAT89_INVALID);
    cat89_extension_vec_free(&vec, NULL);
    T_EQ_UL(vec.len, 0);
    T_ASSERT(vec.data == NULL);
    cat89_extension_vec_free(&vec, NULL);
}

int main(void)
{
    T_START();
    test_tokens();
    test_invalid_and_null_context();
    test_storage();
    return T_END() ? 0 : 1;
}
