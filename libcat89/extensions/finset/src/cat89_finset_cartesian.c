#include "cat89.h"
#include "cat89/functor.h"
#include "cat89/monoidal.h"
#include "cat89/symmetric.h"
#include <cat89/extension.h>
#include <cat89/finset.h>
#include <cat89/product.h>
#include <string.h>

struct tensor_ctx
{
    cat89_category *category;
    cat89_category *product;
    cat89_allocator allocator;
};

static cat89_status tensor_obj(struct tensor_ctx *t, const cat89_obj *a,
                               const cat89_obj *b, const cat89_obj **out)
{
    size_t n = 0;
    size_t m = 0;
    size_t product = 0;
    cat89_status st;

    st = cat89_finset_cardinality(t->category, a, &n);
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(t->category, b, &m);
    }
    if (st == CAT89_OK)
    {
        st = cat89_extension_size_mul(n, m, &product);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_obj(t->category, product, out);
    }
    return st;
}

static cat89_status map_obj(void *ctx, const cat89_obj *obj,
                            const cat89_obj **out)
{
    struct tensor_ctx *t = ctx;

    return tensor_obj(t, cat89_product_left_obj(t->product, obj),
                      cat89_product_right_obj(t->product, obj), out);
}

static cat89_status size_at(cat89_category *c, const cat89_mor *mor, int source,
                            size_t *out)
{
    const cat89_obj *obj = NULL;
    cat89_status st;

    st = source ? cat89_dom(c, mor, &obj) : cat89_cod(c, mor, &obj);
    if (st != CAT89_OK)
    {
        return st;
    }
    return cat89_finset_cardinality(c, obj, out);
}

static cat89_status map_alloc(const cat89_allocator *a, size_t n, size_t **out)
{
    size_t bytes = 0;
    cat89_status st;

    *out = NULL;
    if (n == 0)
    {
        return CAT89_OK;
    }
    st = cat89_extension_size_mul(n, sizeof(size_t), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    *out = cat89_extension_alloc(a, bytes);
    return *out == NULL ? CAT89_NOMEM : CAT89_OK;
}

static cat89_status tensor_index(struct tensor_ctx *t, const cat89_mor *f,
                                 const cat89_mor *g, size_t i, size_t width,
                                 size_t target_width, size_t *out)
{
    size_t a = 0;
    size_t b = 0;
    cat89_status st;

    st = cat89_finset_apply(t->category, f, i / width, &a);
    if (st == CAT89_OK)
    {
        st = cat89_finset_apply(t->category, g, i % width, &b);
    }
    if (st == CAT89_OK)
    {
        *out = a * target_width + b;
    }
    return st;
}

static cat89_status map_mor(void *ctx, cat89_mor *mor, cat89_mor **out)
{
    struct tensor_ctx *t = ctx;
    const cat89_mor *f = cat89_product_left_mor(t->product, mor);
    const cat89_mor *g = cat89_product_right_mor(t->product, mor);
    const cat89_obj *a = NULL;
    const cat89_obj *b = NULL;
    const cat89_obj *dom = NULL;
    const cat89_obj *cod = NULL;
    size_t n = 0;
    size_t width = 0;
    size_t target_width = 0;
    size_t i;
    size_t *map = NULL;
    cat89_status st;

    st = cat89_dom(t->product, mor, &a);
    if (st == CAT89_OK)
    {
        st = cat89_cod(t->product, mor, &b);
    }
    if (st == CAT89_OK)
    {
        st = map_obj(t, a, &dom);
    }
    if (st == CAT89_OK)
    {
        st = map_obj(t, b, &cod);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(t->category, dom, &n);
    }
    if (st == CAT89_OK)
    {
        st = size_at(t->category, g, 1, &width);
    }
    if (st == CAT89_OK)
    {
        st = size_at(t->category, g, 0, &target_width);
    }
    if (st == CAT89_OK)
    {
        st = map_alloc(&t->allocator, n, &map);
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < n && st == CAT89_OK; ++i)
        {
            st = tensor_index(t, f, g, i, width, target_width, &map[i]);
        }
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_mor(t->category, dom, cod, map, n, out);
    }
    if (map != NULL)
    {
        cat89_extension_free(&t->allocator, map);
    }
    return st;
}

static void tensor_destroy(void *ctx)
{
    struct tensor_ctx *t = ctx;

    cat89_extension_free(&t->allocator, t);
}

static const cat89_functor_ops tensor_ops = {map_obj, map_mor, tensor_destroy};

static cat89_status swap(void *ctx, const cat89_obj *a, const cat89_obj *b,
                         cat89_mor **out)
{
    struct tensor_ctx *t = ctx;
    const cat89_obj *ab = NULL;
    const cat89_obj *ba = NULL;
    size_t n = 0;
    size_t m = 0;
    size_t count = 0;
    size_t i;
    size_t *map = NULL;
    cat89_status st;

    st = tensor_obj(t, a, b, &ab);
    if (st == CAT89_OK)
    {
        st = tensor_obj(t, b, a, &ba);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(t->category, a, &n);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(t->category, b, &m);
    }
    if (st == CAT89_OK)
    {
        st = cat89_finset_cardinality(t->category, ab, &count);
    }
    if (st == CAT89_OK)
    {
        st = map_alloc(&t->allocator, count, &map);
    }
    if (st == CAT89_OK)
    {
        for (i = 0; i < count; ++i)
        {
            map[i] = (i % m) * n + i / m;
        }
        st = cat89_finset_mor(t->category, ab, ba, map, count, out);
    }
    if (map != NULL)
    {
        cat89_extension_free(&t->allocator, map);
    }
    return st;
}

static const cat89_symmetric_ops symmetry_ops = {swap, NULL};

cat89_status cat89_finset_cartesian_new(cat89_category *category,
                                        const cat89_allocator *allocator,
                                        cat89_symmetric **out)
{
    cat89_category *product = NULL;
    cat89_functor *tensor = NULL;
    cat89_monoidal *monoidal = NULL;
    const cat89_obj *unit = NULL;
    struct tensor_ctx *t;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if (!cat89_finset_is_category(category))
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    st = cat89_product_category_new(category, category, allocator, &product);
    if (st != CAT89_OK)
    {
        return st;
    }
    t = cat89_extension_alloc(allocator, sizeof(*t));
    if (t == NULL)
    {
        cat89_category_release(product);
        return CAT89_NOMEM;
    }
    t->category = category;
    t->product = product;
    t->allocator = *allocator;
    st = cat89_functor_new(product, category, &tensor_ops, t, allocator,
                           &tensor);
    cat89_category_release(product);
    if (st != CAT89_OK)
    {
        tensor_destroy(t);
        return st;
    }
    st = cat89_finset_obj(category, 1, &unit);
    if (st == CAT89_OK)
    {
        st = cat89_monoidal_new(tensor, unit, allocator, &monoidal);
    }
    if (st == CAT89_OK)
    {
        st = cat89_symmetric_new(monoidal, &symmetry_ops, t, allocator, out);
    }
    cat89_monoidal_release(monoidal);
    cat89_functor_release(tensor);
    return st;
}
