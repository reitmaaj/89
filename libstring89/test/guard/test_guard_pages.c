/* test_guard_pages.c - no read may pass the reported length.
 *
 * Input bytes are placed so that the final byte abuts an inaccessible page;
 * any strlen-style scan or off-by-one read faults immediately. This test is
 * POSIX-specific and runs outside the green source gate.
 */

#define _GNU_SOURCE

#include "string89.h"
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "string89_test.h"

static void exercise(const unsigned char *data, size_t len, const char *what)
{
    string89_view v;
    string89 s;
    string89_buf b;
    size_t at;
    int r;

    r = string89_view_init(&v, data, len);
    string89_test_check_status(r, STRING89_OK, what);
    string89_test_valid_view(v, what);
    string89_test_check(string89_view_equal(v, v) != 0, what);
    string89_test_check(string89_view_compare(v, v) == 0, what);
    r = string89_view_find(v, v, 0, &at);
    string89_test_check_status(r, STRING89_OK, what);
    string89_test_check(at == 0, what);

    string89_init(&s);
    r = string89_from_view(&s, NULL, v);
    string89_test_check_status(r, STRING89_OK, what);
    string89_free(&s, NULL);

    string89_buf_init(&b);
    r = string89_buf_set(&b, NULL, v);
    string89_test_check_status(r, STRING89_OK, what);
    r = string89_buf_append(&b, NULL, v);
    string89_test_check_status(r, STRING89_OK, what);
    string89_test_check(b.len == len * 2, what);
    string89_buf_free(&b, NULL);
}

/* Independent source and destination regions, each ending immediately before
 * a protected page. The destination buffer is fabricated over the mapping,
 * so every operation must stay inside its capacity and never reallocate the
 * non-malloc region. */
static void exercise_separate_guards(long page)
{
    static const unsigned char text[] = {'a', 0xC3, 0xA9};
    unsigned char *srcreg;
    unsigned char *dstreg;
    unsigned char *src;
    unsigned char *dst;
    string89_view v;
    string89_buf b;
    size_t at;
    int r;

    srcreg =
        (unsigned char *)mmap(NULL, (size_t)page * 2, PROT_READ | PROT_WRITE,
                              MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (srcreg == MAP_FAILED)
    {
        string89_test_check(0, "guard2: mmap src");
        return;
    }
    dstreg =
        (unsigned char *)mmap(NULL, (size_t)page * 2, PROT_READ | PROT_WRITE,
                              MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (dstreg == MAP_FAILED)
    {
        string89_test_check(0, "guard2: mmap dst");
        munmap(srcreg, (size_t)page * 2);
        return;
    }
    r = mprotect(srcreg + page, (size_t)page, PROT_NONE);
    string89_test_check(r == 0, "guard2: src mprotect");
    r = mprotect(dstreg + page, (size_t)page, PROT_NONE);
    string89_test_check(r == 0, "guard2: dst mprotect");

    src = srcreg + page - sizeof(text);
    memcpy(src, text, sizeof(text));
    r = string89_view_init(&v, src, sizeof(text));
    string89_test_check_status(r, STRING89_OK, "guard2: src view");

    dst = dstreg + page - 32;
    b.data = dst;
    b.len = 0;
    b.cap = 32;

    r = string89_buf_set(&b, NULL, v);
    string89_test_check_status(r, STRING89_OK, "guard2: set");
    r = string89_buf_append(&b, NULL, v);
    string89_test_check_status(r, STRING89_OK, "guard2: append");
    r = string89_buf_append(&b, NULL, v);
    string89_test_check_status(r, STRING89_OK, "guard2: append 2");
    r = string89_buf_insert(&b, NULL, 3, v);
    string89_test_check_status(r, STRING89_OK, "guard2: insert");
    r = string89_buf_replace(&b, NULL, 0, 3, v);
    string89_test_check_status(r, STRING89_OK, "guard2: replace");
    string89_test_valid_buf(&b, "guard2: valid");

    r = string89_view_find(string89_buf_view(&b), v, 0, &at);
    string89_test_check_status(r, STRING89_OK, "guard2: find");
    string89_test_check(at == 0, "guard2: find at 0");
    string89_test_check(string89_view_compare(string89_buf_view(&b),
                                              string89_buf_view(&b)) == 0,
                        "guard2: compare");
    string89_test_check(
        string89_view_equal(string89_buf_view(&b), string89_buf_view(&b)) != 0,
        "guard2: equal");

    /* b must not be freed: its fabricated block belongs to the mapping. */
    munmap(srcreg, (size_t)page * 2);
    munmap(dstreg, (size_t)page * 2);
}

int main(void)
{
    long page;
    unsigned char *base;
    unsigned char *mid;
    unsigned char *data;
    int r;

    page = sysconf(_SC_PAGESIZE);
    if (page <= 0)
    {
        string89_test_check(0, "guard: page size");
        return string89_test_report();
    }
    base = (unsigned char *)mmap(NULL, (size_t)page * 3, PROT_READ | PROT_WRITE,
                                 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (base == MAP_FAILED)
    {
        string89_test_check(0, "guard: mmap");
        return string89_test_report();
    }
    mid = base + page;
    r = mprotect(base, (size_t)page, PROT_NONE);
    string89_test_check(r == 0, "guard: lower mprotect");
    r = mprotect(base + (size_t)page * 2, (size_t)page, PROT_NONE);
    string89_test_check(r == 0, "guard: upper mprotect");

    /* ASCII + 2-byte + 3-byte ending at the last accessible byte. */
    data = base + (size_t)page * 2 - 6;
    data[0] = 0x41;
    data[1] = 0xC3;
    data[2] = 0xA9;
    data[3] = 0xE2;
    data[4] = 0x82;
    data[5] = 0xAC;
    exercise(data, 6, "guard: mixed ends at page edge");

    /* One 4-byte scalar ending at the last accessible byte. */
    data = base + (size_t)page * 2 - 4;
    data[0] = 0xF0;
    data[1] = 0x90;
    data[2] = 0x8D;
    data[3] = 0x88;
    exercise(data, 4, "guard: 4-byte ends at page edge");

    /* Bytes starting at the first accessible byte. */
    data = mid;
    data[0] = 0x41;
    data[1] = 0xC3;
    data[2] = 0xA9;
    exercise(data, 3, "guard: starts at page start");

    /* Empty view at the guard boundary reads nothing. */
    {
        string89_view v;

        r = string89_view_init(&v, base + (size_t)page * 2, 0);
        string89_test_check_status(r, STRING89_OK, "guard: empty at edge");
        r = string89_view_is_boundary(v, 0);
        string89_test_check(r == 1, "guard: empty boundary");
    }

    exercise_separate_guards(page);

    munmap(base, (size_t)page * 3);
    return string89_test_report();
}
