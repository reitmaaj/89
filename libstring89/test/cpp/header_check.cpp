/* header_check.cpp - the public header compiles under C++23 and keeps its
 * C ABI shape. */

#include <cstddef>

#include "string89.h"

static_assert(sizeof(string89_view) == sizeof(void *) + sizeof(std::size_t),
              "string89_view layout");
static_assert(sizeof(string89) == sizeof(void *) + sizeof(std::size_t),
              "string89 layout");
static_assert(sizeof(string89_buf) ==
                  sizeof(void *) + 2 * sizeof(std::size_t),
              "string89_buf layout");

int main()
{
    string89 s;

    string89_init(&s);
    if (s.data == nullptr)
    {
        if (s.len == 0)
        {
            return 0;
        }
    }
    return 1;
}
