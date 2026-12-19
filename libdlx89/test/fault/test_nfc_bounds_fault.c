/* Exercise dependency failures without allocating multi-exabyte inputs.
 * The test-only link substitutes the three Unicode normalization functions;
 * production and ordinary conformance tests link the real implementation. */
#include "dlx89.h"
#include "unicode89.h"
#include <stddef.h>
#include <unicode89/normalize.h>

#include "dlx89_priv.h"
#include "dlx89_test.h"

static int work_status;
static int output_status;
static unsigned int output_calls;
static unsigned int normalize_calls;

int unicode89_normalize_work_bound(const unsigned char *s, size_t n,
                                   size_t *cp_bound)
{
    (void)s;
    (void)n;
    if (work_status == UNICODE89_OK)
    {
        *cp_bound = 1;
    }
    return work_status;
}

int unicode89_normalize_out_bound(const unsigned char *s, size_t n,
                                  size_t *byte_bound)
{
    (void)s;
    (void)n;
    ++output_calls;
    if (output_status == UNICODE89_OK)
    {
        *byte_bound = 4;
    }
    return output_status;
}

int unicode89_normalize_ex(int mode, const unsigned char *s, size_t n,
                           unsigned char *dst, size_t dst_cap,
                           unicode89_cp *work, size_t work_cap)
{
    (void)mode;
    (void)s;
    (void)n;
    (void)dst;
    (void)dst_cap;
    (void)work;
    (void)work_cap;
    ++normalize_calls;
    return UNICODE89_EWORK;
}

int main(void)
{
    static const unsigned char value[] = "a";

    work_status = UNICODE89_EOVERFLOW;
    output_status = UNICODE89_OK;
    T_STATUS(dlx89_priv_check_nfc(NULL, value, 1), DLX89_ELIMIT);
    T_ASSERT(output_calls == 0);

    work_status = UNICODE89_EUTF8;
    T_STATUS(dlx89_priv_check_nfc(NULL, value, 1), DLX89_EUTF8);
    T_ASSERT(output_calls == 0);

    work_status = UNICODE89_OK;
    output_status = UNICODE89_EOVERFLOW;
    T_STATUS(dlx89_priv_check_nfc(NULL, value, 1), DLX89_ELIMIT);

    output_status = UNICODE89_EUTF8;
    T_STATUS(dlx89_priv_check_nfc(NULL, value, 1), DLX89_EUTF8);
    T_ASSERT(output_calls == 2);
    T_ASSERT(normalize_calls == 0);
    return dlx89_test_summary();
}
