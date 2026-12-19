/* test_unicode_version.c - Tier 22: pin the Unicode version and XID/NFC facts.
 *
 * These assertions fail loudly if the sibling libunicode89 tables change, so
 * a host Unicode upgrade cannot silently redefine the DLX language. */

#include "dlx89.h"
#include <string.h>

#include <unicode89.h>
#include <unicode89/identifier.h>

#include "dlx89_priv.h"
#include "dlx89_test.h"

static void test_version(void)
{
    T_ASSERT(strcmp(unicode89_unicode_version(), "17.0.0") == 0);
}

static void test_xid_start(void)
{
    T_ASSERT(dlx89_priv_xid_start(0x41u) != 0);    /* A */
    T_ASSERT(dlx89_priv_xid_start(0x03B1u) != 0);  /* GREEK ALPHA */
    T_ASSERT(dlx89_priv_xid_start(0x0440u) != 0);  /* CYRILLIC ER */
    T_ASSERT(dlx89_priv_xid_start(0x4E00u) != 0);  /* CJK unified */
    T_ASSERT(dlx89_priv_xid_start(0xAC01u) != 0);  /* HANGUL SYLLABLE */
    T_ASSERT(dlx89_priv_xid_start(0x1F600u) == 0); /* emoji */
    T_ASSERT(dlx89_priv_xid_start(0x0030u) == 0);  /* digit */
    T_ASSERT(dlx89_priv_xid_start(0x00A0u) == 0);  /* no-break space */
}

static void test_xid_continue(void)
{
    T_ASSERT(dlx89_priv_xid_continue(0x0030u) != 0); /* digit */
    T_ASSERT(dlx89_priv_xid_continue(0x0301u) != 0); /* combining acute */
    T_ASSERT(dlx89_priv_xid_continue(0x4E00u) != 0); /* CJK */
    T_ASSERT(dlx89_priv_xid_continue(0x1F600u) == 0);
    T_ASSERT(dlx89_priv_xid_continue(0x00A0u) == 0);
}

static void test_nfc_pins(void)
{
    static const unsigned char composed[] = {0xC3, 0xA9};        /* e-acute */
    static const unsigned char decomposed[] = {'e', 0xCC, 0x81}; /* e + acute */
    static const unsigned char hangul[] = {0xEA, 0xB0, 0x81};    /* 각 */

    T_STATUS(dlx89_priv_check_nfc(NULL, composed, sizeof(composed)), DLX89_OK);
    T_STATUS(dlx89_priv_check_nfc(NULL, decomposed, sizeof(decomposed)),
             DLX89_ENFC);
    T_STATUS(dlx89_priv_check_nfc(NULL, hangul, sizeof(hangul)), DLX89_OK);
}

int main(void)
{
    test_version();
    test_xid_start();
    test_xid_continue();
    test_nfc_pins();
    return dlx89_test_summary();
}
