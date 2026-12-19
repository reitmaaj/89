/* C++98/C++23 client: link both the core and a dependency-free extension,
 * and exercise allocation callbacks invoked by C code. */
#include <cat89.h>
#include <cat89/finset.h>
#include <cstdlib>

struct allocation_state
{
    size_t live;
    size_t calls;
};

extern "C"
{
    static void *client_alloc(void *ctx, size_t size)
    {
        allocation_state *state = static_cast<allocation_state *>(ctx);
        void *ptr = std::malloc(size);
        if (ptr != 0)
        {
            ++state->live;
            ++state->calls;
        }
        return ptr;
    }

    static void *client_realloc(void *ctx, void *ptr, size_t size)
    {
        if (ptr == 0)
        {
            return client_alloc(ctx, size);
        }
        return std::realloc(ptr, size);
    }

    static void client_free(void *ctx, void *ptr)
    {
        if (ptr != 0)
        {
            allocation_state *state = static_cast<allocation_state *>(ctx);
            --state->live;
            std::free(ptr);
        }
    }
}

int main()
{
    allocation_state state = {0, 0};
    cat89_allocator allocator = {&state, client_alloc, client_realloc,
                                 client_free};
    cat89_category *category = 0;
    cat89_eq *eq = 0;
    const cat89_obj *object = 0;
    cat89_mor *identity = 0;
    size_t result = 0;
    int rc = 1;

    if (cat89_finset_category_new(&allocator, &category, &eq) != CAT89_OK)
    {
        return 1;
    }
    if (cat89_finset_obj(category, 3, &object) == CAT89_OK &&
        cat89_identity(category, object, &identity) == CAT89_OK &&
        cat89_finset_apply(category, identity, 2, &result) == CAT89_OK &&
        result == 2)
    {
        rc = 0;
    }
    cat89_mor_release(category, identity);
    cat89_eq_release(eq);
    cat89_category_release(category);
    return rc == 0 && state.live == 0 && state.calls != 0 ? 0 : 1;
}
