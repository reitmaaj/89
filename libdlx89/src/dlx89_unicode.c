/* dlx89_unicode.c - UAX #31 identifier predicates and NFC verification.
 *
 * Both capabilities are delegated to libunicode89. NFC is verified by
 * normalizing the identifier and comparing bytes: a mismatch means the input
 * is not in NFC and is rejected without being rewritten.
 */

#include "dlx89.h"
#include "unicode89.h"
#include <string.h>

#include <unicode89/identifier.h>
#include <unicode89/normalize.h>

#include "dlx89_priv.h"

int dlx89_priv_xid_start(unsigned int cp)
{
    int r;

    r = unicode89_identifier_xid_start(cp);
    return r;
}

int dlx89_priv_xid_continue(unsigned int cp)
{
    int r;

    r = unicode89_identifier_xid_continue(cp);
    return r;
}

static dlx89_status nfc_null_status(size_t len)
{
    if (len != 0)
    {
        return DLX89_EINVAL;
    }
    return DLX89_OK;
}

static dlx89_status nfc_bounds(const unsigned char *bytes, size_t len,
                               size_t *work_cap, size_t *out_cap)
{
    int r;

    r = unicode89_normalize_work_bound(bytes, len, work_cap);
    if (r != UNICODE89_OK)
    {
        return r == UNICODE89_EOVERFLOW ? DLX89_ELIMIT : DLX89_EUTF8;
    }
    r = unicode89_normalize_out_bound(bytes, len, out_cap);
    if (r != UNICODE89_OK)
    {
        return r == UNICODE89_EOVERFLOW ? DLX89_ELIMIT : DLX89_EUTF8;
    }
    return DLX89_OK;
}

static dlx89_status nfc_verdict(const unsigned char *dst, int written,
                                const unsigned char *src, size_t len)
{
    int same;

    if ((size_t)written != len)
    {
        return DLX89_ENFC;
    }
    same = memcmp(dst, src, len);
    if (same != 0)
    {
        return DLX89_ENFC;
    }
    return DLX89_OK;
}

static dlx89_status nfc_compare(const dlx89_alloc *alloc,
                                const unsigned char *bytes, size_t len,
                                size_t work_cap, size_t out_cap)
{
    unicode89_cp *work;
    unsigned char *dst;
    dlx89_status st;
    size_t work_bytes;
    int written;

    work_bytes = work_cap * sizeof(unicode89_cp);
    work = dlx89_priv_malloc(alloc, work_bytes);
    if (work == NULL)
    {
        return DLX89_ENOMEM;
    }
    dst = dlx89_priv_malloc(alloc, out_cap);
    if (dst == NULL)
    {
        dlx89_priv_free(alloc, work);
        return DLX89_ENOMEM;
    }
    written =
        unicode89_normalize_ex(0, bytes, len, dst, out_cap, work, work_cap);
    dlx89_priv_free(alloc, work);
    st = nfc_verdict(dst, written, bytes, len);
    dlx89_priv_free(alloc, dst);
    return st;
}

dlx89_status dlx89_priv_check_nfc(const dlx89_alloc *alloc,
                                  const unsigned char *bytes, size_t len)
{
    dlx89_status st;
    size_t work_cap = 0;
    size_t out_cap = 0;

    if (bytes == NULL)
    {
        st = nfc_null_status(len);
        return st;
    }
    st = nfc_bounds(bytes, len, &work_cap, &out_cap);
    if (st != DLX89_OK)
    {
        return st;
    }
    st = nfc_compare(alloc, bytes, len, work_cap, out_cap);
    return st;
}
