#include <cat89/finset.h>
#include <cat89/generator.h>
#include <test.h>
#include <stdlib.h>

int cat89_test_failures = 0;

struct iter
{
    const cat89_obj *source;
    int done;
};

static cat89_status open_iter(void *ctx, const cat89_obj *source, void **out)
{
    struct iter *i;

    (void)ctx;
    i = malloc(sizeof(*i));
    if (i == NULL)
    {
        return CAT89_NOMEM;
    }
    i->source = source;
    i->done = 0;
    *out = i;
    return CAT89_OK;
}

static cat89_status next_iter(void *ctx, void *iter, cat89_mor **out,
                               int *done)
{
    struct iter *i = iter;
    cat89_status st;

    *done = i->done;
    if (*done)
    {
        return CAT89_OK;
    }
    st = cat89_identity(ctx, i->source, out);
    if (st == CAT89_OK)
    {
        i->done = 1;
    }
    return st;
}

static void close_iter(void *ctx, void *iter)
{
    (void)ctx;
    free(iter);
}

int main(void)
{
    const cat89_generator_ops ops = {open_iter, next_iter, close_iter, NULL};
    cat89_category *c = NULL;
    cat89_generator *g = NULL;
    cat89_generator_iter *i = NULL;
    const cat89_obj *a = NULL;
    cat89_mor *f = NULL;
    int done;

    T_START();
    T_STATUS(cat89_finset_category_new(NULL, &c, NULL), CAT89_OK);
    T_STATUS(cat89_finset_obj(c, 2, &a), CAT89_OK);
    T_STATUS(cat89_generator_new(c, &ops, c, NULL, &g), CAT89_OK);
    T_STATUS(cat89_generator_iter_open(g, a, &i), CAT89_OK);
    cat89_generator_release(g);
    T_STATUS(cat89_generator_iter_next(i, &f, &done), CAT89_OK);
    T_ASSERT(!done && f != NULL);
    cat89_mor_release(c, f);
    T_STATUS(cat89_generator_iter_next(i, &f, &done), CAT89_OK);
    T_ASSERT(done && f == NULL);
    T_STATUS(cat89_generator_iter_next(i, &f, &done), CAT89_OK);
    T_ASSERT(done && f == NULL);
    cat89_generator_iter_close(i);
    cat89_category_release(c);
    return T_END() ? 0 : 1;
}
