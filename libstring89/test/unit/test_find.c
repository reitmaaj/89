/* test_find.c - byte substring search. */

#include "string89.h"
#include "string89_test.h"
#include <stddef.h>

static string89_view view_of_bytes(const unsigned char *b, size_t n)
{
    string89_view v;
    int r;

    r = string89_view_init(&v, b, n);
    string89_test_check_status(r, STRING89_OK, "find: view accepted");
    return v;
}

static void test_find_positions(void)
{
    static const unsigned char hay[] = "abcabc";
    static const unsigned char needle[] = "abc";
    static const unsigned char absent[] = "xyz";
    static const unsigned char c[] = "c";
    string89_view h;
    string89_view n;
    size_t at;
    int r;

    h = view_of_bytes(hay, 6);
    n = view_of_bytes(needle, 3);

    r = string89_view_find(h, n, 0, &at);
    string89_test_check_status(r, STRING89_OK, "find: present");
    string89_test_check(at == 0, "find: at start");
    r = string89_view_find(h, n, 1, &at);
    string89_test_check_status(r, STRING89_OK, "find: from 1");
    string89_test_check(at == 3, "find: repeated at 3");
    r = string89_view_find(h, n, 4, &at);
    string89_test_check_status(r, STRING89_OK, "find: from 4");
    string89_test_check(at == STRING89_NPOS, "find: absent after 4");
    r = string89_view_find(h, view_of_bytes(absent, 3), 0, &at);
    string89_test_check_status(r, STRING89_OK, "find: absent");
    string89_test_check(at == STRING89_NPOS, "find: absent NPOS");
    r = string89_view_find(h, view_of_bytes(c, 1), 0, &at);
    string89_test_check_status(r, STRING89_OK, "find: single byte");
    string89_test_check(at == 2, "find: single byte at 2");
    r = string89_view_find(h, view_of_bytes(c, 1), 3, &at);
    string89_test_check_status(r, STRING89_OK, "find: from match");
    string89_test_check(at == 5, "find: next match");
}

static void test_find_empty(void)
{
    static const unsigned char hay[] = "abc";
    string89_view h;
    string89_view empty;
    size_t at;
    int r;

    h = view_of_bytes(hay, 3);
    empty = view_of_bytes(NULL, 0);

    r = string89_view_find(h, empty, 0, &at);
    string89_test_check_status(r, STRING89_OK, "find: empty needle");
    string89_test_check(at == 0, "find: empty at 0");
    r = string89_view_find(h, empty, 3, &at);
    string89_test_check_status(r, STRING89_OK, "find: empty at end");
    string89_test_check(at == 3, "find: empty offset");
    r = string89_view_find(view_of_bytes(NULL, 0), empty, 0, &at);
    string89_test_check_status(r, STRING89_OK, "find: empty in empty");
    string89_test_check(at == 0, "find: empty in empty at 0");
}

static void test_find_multibyte(void)
{
    static const unsigned char hay[] = {0x41, 0xE2, 0x82, 0xAC,
                                        0x42, 0xC2, 0xA2};
    static const unsigned char euro[] = {0xE2, 0x82, 0xAC};
    static const unsigned char cent[] = {0xC2, 0xA2};
    string89_view h;
    size_t at;
    int b;
    int r;

    h = view_of_bytes(hay, 7);
    r = string89_view_find(h, view_of_bytes(euro, 3), 0, &at);
    string89_test_check_status(r, STRING89_OK, "find: multibyte needle");
    string89_test_check(at == 1, "find: multibyte at 1");
    b = string89_view_is_boundary(h, at);
    string89_test_check(b == 1, "find: match is a scalar boundary");

    r = string89_view_find(h, view_of_bytes(cent, 2), 0, &at);
    string89_test_check_status(r, STRING89_OK, "find: cent needle");
    string89_test_check(at == 5, "find: cent at 5");
    b = string89_view_is_boundary(h, at);
    string89_test_check(b == 1, "find: cent match is a boundary");

    /* A valid needle never begins with a continuation byte, so no match can
     * begin inside the euro scalar: from inside it the search is rejected. */
    at = 99;
    r = string89_view_find(h, view_of_bytes(cent, 2), 2, &at);
    string89_test_check_status(r, STRING89_EBOUND, "find: from inside scalar");
    string89_test_check(at == 99, "find: inside scalar leaves offset");
}

static void test_find_embedded_nul(void)
{
    static const unsigned char hay[] = {'a', 0x00, 'b', 'c'};
    static const unsigned char needle[] = {0x00, 'b'};
    string89_view h;
    size_t at;
    int r;

    h = view_of_bytes(hay, 4);
    r = string89_view_find(h, view_of_bytes(needle, 2), 0, &at);
    string89_test_check_status(r, STRING89_OK, "find: NUL needle");
    string89_test_check(at == 1, "find: NUL at 1");
}

static void test_find_bad_from(void)
{
    static const unsigned char hay[] = {0x41, 0xE2, 0x82, 0xAC};
    string89_view h;
    size_t at;
    int r;

    h = view_of_bytes(hay, 4);
    at = 99;
    r = string89_view_find(h, view_of_bytes(NULL, 0), 5, &at);
    string89_test_check_status(r, STRING89_ERANGE, "find: from past end");
    string89_test_check(at == 99, "find: bad from leaves offset");
    r = string89_view_find(h, view_of_bytes(NULL, 0), 2, &at);
    string89_test_check_status(r, STRING89_EBOUND, "find: from inside scalar");
    string89_test_check(at == 99, "find: EBOUND leaves offset");
}

int main(void)
{
    test_find_positions();
    test_find_empty();
    test_find_multibyte();
    test_find_embedded_nul();
    test_find_bad_from();
    return string89_test_report();
}
