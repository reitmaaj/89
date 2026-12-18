/* header_check.cpp - the public header compiles in C++98 and C++23
 * and keeps its C ABI shape. */

#include <cstddef>

#include "string89.h"

/* C++98-compatible compile-time layout assertions. */
typedef char string89_view_layout[
    sizeof(string89_view) == sizeof(void *) + sizeof(std::size_t) ? 1 : -1];
typedef char string89_layout[
    sizeof(string89) == sizeof(void *) + sizeof(std::size_t) ? 1 : -1];
typedef char string89_buf_layout[
    sizeof(string89_buf) == sizeof(void *) + 2 * sizeof(std::size_t) ? 1 : -1];

int main()
{
    string89 s;

    string89_init(&s);
    if (s.data == 0)
    {
        if (s.len == 0)
        {
            return 0;
        }
    }
    return 1;
}
