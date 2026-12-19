/* test_priv.c - private seams and boundary guards. */

#include "dlx89.h"
#include <string.h>

#include "dlx89_priv.h"
#include "dlx89_test.h"

static void test_alloc_seam(void)
{
    dlx89_alloc alloc;
    void *p;

    dlx89_alloc_init(NULL);
    p = dlx89_priv_malloc(NULL, 0);
    T_ASSERT(p != NULL);
    dlx89_priv_free(NULL, p);

    p = dlx89_priv_realloc(NULL, NULL, 0);
    T_ASSERT(p != NULL);
    dlx89_priv_free(NULL, p);

    dlx89_priv_free(NULL, NULL);

    memset(&alloc, 0, sizeof(alloc));
    dlx89_alloc_init(&alloc);
    p = dlx89_priv_malloc(&alloc, 16);
    T_ASSERT(p != NULL);
    p = dlx89_priv_realloc(&alloc, p, 32);
    T_ASSERT(p != NULL);
    dlx89_priv_free(&alloc, p);
}

static void test_program_seam(void)
{
    dlx89_program *p;
    void *a;

    p = NULL;
    T_STATUS(dlx89_priv_program_new(NULL, &p), DLX89_OK);
    T_ASSERT(p != NULL);
    if (p != NULL)
    {
        a = dlx89_priv_arena_alloc(p, 0);
        T_ASSERT(a != NULL);
        dlx89_priv_program_free(p);
    }
}

static void test_cursor_malformed(void)
{
    static const unsigned char bad[] = {0x80};
    dlx89_cursor c;
    unsigned int cp;

    dlx89_priv_cursor_init(&c, bad, sizeof(bad));
    cp = 0;
    T_ASSERT(dlx89_priv_cursor_peek(&c, &cp) == -1);
    T_ASSERT(dlx89_priv_cursor_next(&c, &cp) == -1);
}

static void test_nfc_malformed(void)
{
    static const unsigned char bad[] = {0xC0, 0x80};

    T_STATUS(dlx89_priv_check_nfc(NULL, bad, sizeof(bad)), DLX89_EUTF8);
}

int main(void)
{
    test_alloc_seam();
    test_program_seam();
    test_cursor_malformed();
    test_nfc_malformed();
    return dlx89_test_summary();
}
