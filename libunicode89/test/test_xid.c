#include "test.h"
#include "unicode89.h"
#include <stddef.h>
#include <unicode89/identifier.h>

typedef int (*identifier_predicate)(unicode89_cp);

static void check_ranges(void)
{
    static const identifier_predicate predicates[] = {
        unicode89_identifier_xid_start,
        unicode89_identifier_xid_continue,
        unicode89_identifier_id_start,
        unicode89_identifier_id_continue,
        unicode89_identifier_default_ignorable,
        unicode89_identifier_pattern_syntax,
        unicode89_identifier_pattern_whitespace,
        unicode89_identifier_join_control
    };
    size_t i, j;
    unicode89_cp lo = 0, hi = 0, cp;
    for (i = 0; i < sizeof(predicates)/sizeof(predicates[0]); ++i)
    {
        size_t count;
        unicode89_cp prev;
        unicode89_identifier_property property;
        int yes;

        property = (unicode89_identifier_property)i;
        count = unicode89_identifier_range_count(property);
        unicode89_check(count != 0, "identifier ranges nonempty");
        prev = 0;
        for (j = 0; j < count; ++j)
        {
            unicode89_check(unicode89_identifier_range(property, j, &lo, &hi)
                == UNICODE89_OK, "identifier range lookup");
            unicode89_check(lo <= hi && unicode89_is_scalar(lo) &&
                unicode89_is_scalar(hi) &&
                !(lo < 0xd800U && hi > 0xdfffU),
                "identifier scalar range");
            unicode89_check(j == 0 || lo > prev, "identifier range ordering");
            unicode89_check(predicates[i](lo) && predicates[i](hi),
                "identifier range endpoints");
            prev = hi;
        }
        /* Exhaustive comparison using a linear sweep of the exposed table
           and the independent binary-search predicate interface. */
        j = 0;
        unicode89_check(unicode89_identifier_range(property, j, &lo, &hi)
            == UNICODE89_OK, "identifier first range");
        yes = 1;
        for (cp = 0; cp <= 0x10ffffU; ++cp)
        {
            while (j < count && cp > hi)
            {
                ++j;
                if (j < count)
                    (void)unicode89_identifier_range(property, j, &lo, &hi);
            }
            if (predicates[i](cp) != (j < count && cp >= lo && cp <= hi))
                yes = 0;
        }
        unicode89_check(yes, "identifier ranges exhaustive predicate agreement");
        lo = 7U;
        hi = 9U;
        unicode89_check(unicode89_identifier_range(property, count, &lo, &hi)
            == UNICODE89_ERANGE && lo == 7U && hi == 9U,
            "identifier range bounds atomic");
        unicode89_check(unicode89_identifier_range(property, 0, &lo, &lo)
            == UNICODE89_EINVAL && lo == 7U, "identifier range alias");
    }
    unicode89_check(unicode89_identifier_range_count(
        (unicode89_identifier_property)99) == 0, "unknown identifier property count");
    unicode89_check(unicode89_identifier_range((unicode89_identifier_property)99,
        0, &lo, &hi) == UNICODE89_EINVAL, "unknown identifier property");
}

void test_xid(void)
{
    check_ranges();
    /* ASCII identifier chars */
    unicode89_check(unicode89_identifier_xid_start(0x0041UL) == 1, "XID_Start 'A'");
    unicode89_check(unicode89_identifier_xid_continue(0x005FUL) == 1, "XID_Continue '_'");
    unicode89_check(unicode89_identifier_xid_continue(0x0030UL) == 1, "XID_Continue '0'");

    /* I. reject non-start scalars */
    unicode89_check(unicode89_identifier_xid_start(0x005FUL) == 0, "XID_Start '_' rejected");
    unicode89_check(unicode89_identifier_xid_start(0x0030UL) == 0, "XID_Start '0' rejected");
    unicode89_check(unicode89_identifier_xid_start(0x0020UL) == 0, "XID_Start space rejected");
    unicode89_check(unicode89_identifier_xid_start(0x0301UL) == 0, "XID_Start combining mark rejected");

    /* C. Greek, CJK start */
    unicode89_check(unicode89_identifier_xid_start(0x0391UL) == 1, "XID_Start Greek Alpha");
    unicode89_check(unicode89_identifier_xid_start(0x4E00UL) == 1, "XID_Start CJK ideograph");
    unicode89_check(unicode89_identifier_xid_continue(0x0391UL) == 1, "XID_Continue Greek");

    /* non-scalar rejected */
    unicode89_check(unicode89_identifier_xid_start(0xD800UL) == 0, "XID_Start surrogate rejected");
    unicode89_check(unicode89_identifier_xid_start(0x110000UL) == 0, "XID_Start out-of-range rejected");
}
