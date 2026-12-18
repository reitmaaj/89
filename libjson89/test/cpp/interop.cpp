/* The restored owned-value interface links to C and calls C++ allocators. */
#include <json89/value.h>
#include <json89.h>
#include <cstdlib>
#include <cstring>

struct allocation_state
{
    unsigned live;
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
        }
        return ptr;
    }

    static void client_free(void *ctx, void *ptr)
    {
        allocation_state *state = static_cast<allocation_state *>(ctx);
        --state->live;
        std::free(ptr);
    }
}

int main()
{
    allocation_state state = {0};
    json89_value_alloc allocator;
    json89_value_alloc_init(&allocator);
    allocator.alloc = client_alloc;
    allocator.free = client_free;
    allocator.ctx = &state;
    json89_value *value = 0;
    if (json89_value_string_new(&allocator, "a\0b", 3, &value) != JSON89_OK)
    {
        return 1;
    }
    bool ok = json89_value_kind_of(value) == JSON89_VALUE_STRING &&
              json89_value_string_length(value) == 3 &&
              std::memcmp(json89_value_string_data(value), "a\0b", 3) == 0 &&
              state.live == 1;
    json89_value_release(value);
    return ok && state.live == 0 ? 0 : 1;
}
