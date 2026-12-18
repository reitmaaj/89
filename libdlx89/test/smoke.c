/* smoke.c - one end-to-end path: version, status inspection, allocator seam.
 *
 * The full parse/validate/write path is added at M1 and grows from there. */

#include <string.h>

#include <dlx89.h>

#include "dlx89_test.h"

int main(void)
{
    dlx89_alloc alloc;

    T_ASSERT(strcmp(dlx89_version_string(), "0.0.0") == 0);
    T_ASSERT(strcmp(dlx89_status_name(DLX89_OK), "OK") == 0);
    T_ASSERT(strcmp(dlx89_status_name(DLX89_ENFC), "ENFC") == 0);
    T_ASSERT(strcmp(dlx89_status_name((dlx89_status)-999), "UNKNOWN") == 0);
    T_ASSERT(strcmp(dlx89_status_message(DLX89_OK), "success") == 0);
    T_ASSERT(dlx89_status_message(DLX89_EIO) != NULL);
    T_ASSERT(dlx89_status_message((dlx89_status)-999) != NULL);

    memset(&alloc, 0, sizeof(alloc));
    dlx89_alloc_init(&alloc);
    T_ASSERT(alloc.alloc != NULL);
    T_ASSERT(alloc.realloc != NULL);
    T_ASSERT(alloc.free != NULL);

    return dlx89_test_summary();
}
