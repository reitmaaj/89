/* test_unicode.c - Tier 2: XID_Start/XID_Continue and NFC verification. */

#include "dlx89.h"
#include "unicode89.h"
#include <string.h>

#include "dlx89_priv.h"
#include "dlx89_test.h"

static unsigned int cp_of(const unsigned char *bytes, size_t n)
{
    unicode89_cp cp;
    size_t next;

    cp = 0;
    next = 0;
    T_STATUS(unicode89_utf8_decode(bytes, n, 0, &cp, &next), UNICODE89_OK);
    T_EQ_SIZE(next, n);
    return (unsigned int)cp;
}

static void expect_start_ok(const unsigned char *bytes, size_t n)
{
    T_ASSERT(dlx89_priv_xid_start(cp_of(bytes, n)) != 0);
}

static void expect_start_no(const unsigned char *bytes, size_t n)
{
    T_ASSERT(dlx89_priv_xid_start(cp_of(bytes, n)) == 0);
}

static void test_xid_start(void)
{
    static const unsigned char ascii[] = {'a'};
    static const unsigned char pi[] = {0xCF, 0x80};
    static const unsigned char cyr[] = {0xD1, 0x80};
    static const unsigned char dev[] = {0xE0, 0xA4, 0x95};
    static const unsigned char cjk[] = {0xE7, 0xA5, 0x96};
    static const unsigned char hangul[] = {0xEA, 0xB0, 0x81};
    static const unsigned char digit[] = {'1'};
    static const unsigned char under[] = {'_'};
    static const unsigned char hyphen[] = {'-'};
    static const unsigned char space[] = {' '};
    static const unsigned char emoji[] = {0xF0, 0x9F, 0x98, 0x80};
    static const unsigned char mark[] = {0xCC, 0x81};

    expect_start_ok(ascii, sizeof(ascii));
    expect_start_ok(pi, sizeof(pi));
    expect_start_ok(cyr, sizeof(cyr));
    expect_start_ok(dev, sizeof(dev));
    expect_start_ok(cjk, sizeof(cjk));
    expect_start_ok(hangul, sizeof(hangul));

    expect_start_no(digit, sizeof(digit));
    expect_start_no(under, sizeof(under));
    expect_start_no(hyphen, sizeof(hyphen));
    expect_start_no(space, sizeof(space));
    expect_start_no(emoji, sizeof(emoji));
    expect_start_no(mark, sizeof(mark));
}

static void test_xid_continue(void)
{
    static const unsigned char ascii[] = {'a'};
    static const unsigned char digit[] = {'1'};
    static const unsigned char pi[] = {0xCF, 0x80};
    static const unsigned char cjk[] = {0xE7, 0xA5, 0x96};
    static const unsigned char mark[] = {0xCC, 0x81};
    static const unsigned char hyphen[] = {'-'};

    T_ASSERT(dlx89_priv_xid_continue(cp_of(ascii, sizeof(ascii))) != 0);
    T_ASSERT(dlx89_priv_xid_continue(cp_of(digit, sizeof(digit))) != 0);
    T_ASSERT(dlx89_priv_xid_continue(cp_of(pi, sizeof(pi))) != 0);
    T_ASSERT(dlx89_priv_xid_continue(cp_of(cjk, sizeof(cjk))) != 0);
    T_ASSERT(dlx89_priv_xid_continue(cp_of(mark, sizeof(mark))) != 0);
    T_ASSERT(dlx89_priv_xid_continue(cp_of(hyphen, sizeof(hyphen))) == 0);
}

static void expect_nfc_ok(const unsigned char *bytes, size_t n)
{
    T_STATUS(dlx89_priv_check_nfc(NULL, bytes, n), DLX89_OK);
}

static void expect_nfc_bad(const unsigned char *bytes, size_t n)
{
    T_STATUS(dlx89_priv_check_nfc(NULL, bytes, n), DLX89_ENFC);
}

static void test_nfc(void)
{
    static const unsigned char ascii[] = {'a', 'b', 'c'};
    static const unsigned char cafe[] = {'c', 'a', 'f', 0xC3, 0xA9};
    static const unsigned char greek[] = {0xCE, 0x95, 0xCE, 0xBB, 0xCE, 0xBB,
                                          0xCE, 0xAC, 0xCE, 0xB4, 0xCE, 0xB1};
    static const unsigned char cjk[] = {0xE7, 0xA5, 0x96, 0xE5, 0x85, 0x88};
    static const unsigned char decomp_e[] = {'e', 0xCC, 0x81};
    static const unsigned char decomp_a[] = {'A', 0xCC, 0x8A};
    static const unsigned char bad_order[] = {'a', 0xCC, 0x81, 0xCC, 0xA7};

    expect_nfc_ok(ascii, sizeof(ascii));
    expect_nfc_ok(cafe, sizeof(cafe));
    expect_nfc_ok(greek, sizeof(greek));
    expect_nfc_ok(cjk, sizeof(cjk));

    expect_nfc_bad(decomp_e, sizeof(decomp_e));
    expect_nfc_bad(decomp_a, sizeof(decomp_a));
    expect_nfc_bad(bad_order, sizeof(bad_order));
}

static void test_nfc_contract(void)
{
    static const unsigned char cyr_a[] = {0xD0, 0xB0};
    static const unsigned char lat_a[] = {'a'};
    static const unsigned char greek_o[] = {0xCE, 0xBF};
    static const unsigned char cyr_o[] = {0xD0, 0xBE};
    static const unsigned char lat_o[] = {'o'};

    T_STATUS(dlx89_priv_check_nfc(NULL, NULL, 0), DLX89_OK);
    T_STATUS(dlx89_priv_check_nfc(NULL, NULL, 1), DLX89_EINVAL);

    expect_nfc_ok(cyr_a, sizeof(cyr_a));
    expect_nfc_ok(lat_a, sizeof(lat_a));
    expect_nfc_ok(greek_o, sizeof(greek_o));
    expect_nfc_ok(cyr_o, sizeof(cyr_o));
    expect_nfc_ok(lat_o, sizeof(lat_o));

    T_ASSERT(sizeof(cyr_a) != sizeof(lat_a));
    T_ASSERT(sizeof(cyr_o) != sizeof(lat_o));
}

int main(void)
{
    test_xid_start();
    test_xid_continue();
    test_nfc();
    test_nfc_contract();
    return dlx89_test_summary();
}
