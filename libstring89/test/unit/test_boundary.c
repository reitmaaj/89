/* test_boundary.c - scalar boundary detection. */

#include "string89.h"
#include "string89_test.h"
#include <stddef.h>

/* bytes: 41 E2 82 AC F0 90 8D 88 00
 * scalars: A, U+20AC, U+10348, U+0000
 * boundaries: 0, 1, 4, 8, 9 */
static const unsigned char mixed[] = {0x41, 0xE2, 0x82, 0xAC, 0xF0,
                                      0x90, 0x8D, 0x88, 0x00};

static void test_boundary_table(void)
{
    static const int want[] = {1, 1, 0, 0, 1, 0, 0, 0, 1, 1};
    string89_view v;
    int r;
    size_t i;
    int b;

    r = string89_view_init(&v, mixed, sizeof(mixed));
    string89_test_check_status(r, STRING89_OK, "boundary: view accepted");
    for (i = 0; i <= sizeof(mixed); i += 1)
    {
        b = string89_view_is_boundary(v, i);
        string89_test_check(b == want[i], "boundary: table entry");
    }
}

static void test_boundary_out_of_range(void)
{
    string89_view v;
    int r;
    int b;

    r = string89_view_init(&v, mixed, sizeof(mixed));
    string89_test_check_status(r, STRING89_OK, "boundary: view accepted");
    b = string89_view_is_boundary(v, sizeof(mixed) + 1);
    string89_test_check(b == 0, "boundary: len+1 is not a boundary");
    b = string89_view_is_boundary(v, STRING89_NPOS);
    string89_test_check(b == 0, "boundary: SIZE_MAX is not a boundary");
}

static void test_boundary_empty(void)
{
    string89_view v;
    int r;
    int b;

    r = string89_view_init(&v, NULL, 0);
    string89_test_check_status(r, STRING89_OK, "boundary: empty view");
    b = string89_view_is_boundary(v, 0);
    string89_test_check(b == 1, "boundary: empty offset 0");
    b = string89_view_is_boundary(v, 1);
    string89_test_check(b == 0, "boundary: empty offset 1");
}

static void test_boundary_all_ascii(void)
{
    string89_view v;
    int r;
    size_t i;
    int b;

    r = string89_view_init(&v, (const unsigned char *)"abc", 3);
    string89_test_check_status(r, STRING89_OK, "boundary: ascii view");
    for (i = 0; i <= 3; i += 1)
    {
        b = string89_view_is_boundary(v, i);
        string89_test_check(b == 1, "boundary: ascii offset");
    }
}

int main(void)
{
    test_boundary_table();
    test_boundary_out_of_range();
    test_boundary_empty();
    test_boundary_all_ascii();
    return string89_test_report();
}
