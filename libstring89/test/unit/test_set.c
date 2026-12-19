/* test_set.c - whole-content replacement. */

#include "string89.h"
#include <string.h>

#include "string89_test.h"

static string89_view vbytes(const unsigned char *b, size_t n)
{
    string89_view v;
    int r;

    r = string89_view_init(&v, b, n);
    string89_test_check_status(r, STRING89_OK, "set: view accepted");
    return v;
}

static void set_case(const unsigned char *init, size_t ilen,
                     const unsigned char *src, size_t slen,
                     const unsigned char *want, size_t wlen, const char *what)
{
    string89_buf b;
    int r;

    string89_buf_init(&b);
    if (ilen != 0)
    {
        r = string89_buf_append(&b, NULL, vbytes(init, ilen));
        string89_test_check_status(r, STRING89_OK, what);
    }
    r = string89_buf_set(&b, NULL, vbytes(src, slen));
    string89_test_check_status(r, STRING89_OK, what);
    string89_test_valid_buf(&b, what);
    string89_test_view_is(string89_buf_view(&b), want, wlen, what);
    string89_buf_free(&b, NULL);
}

static void test_set_kinds(void)
{
    static const unsigned char abc[] = "abc";
    static const unsigned char abcdef[] = "abcdef";
    static const unsigned char ab[] = "ab";
    static const unsigned char xyz[] = "xyz";
    static const unsigned char euro[] = {0xE2, 0x82, 0xAC};
    static const unsigned char nul[] = {'a', 0x00, 'b'};
    static const unsigned char empty[] = "";

    set_case(NULL, 0, empty, 0, empty, 0, "set: empty to empty");
    set_case(NULL, 0, abc, 3, abc, 3, "set: empty to ascii");
    set_case(abc, 3, empty, 0, empty, 0, "set: ascii to empty");
    set_case(abcdef, 6, ab, 2, ab, 2, "set: shorter");
    set_case(abc, 3, xyz, 3, xyz, 3, "set: same length");
    set_case(abc, 3, abcdef, 6, abcdef, 6, "set: longer");
    set_case(abc, 3, euro, 3, euro, 3, "set: multibyte");
    set_case(abc, 3, nul, 3, nul, 3, "set: embedded NUL");
}

int main(void)
{
    test_set_kinds();
    return string89_test_report();
}
