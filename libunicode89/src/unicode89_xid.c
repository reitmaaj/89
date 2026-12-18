/* unicode89_xid.c - UAX #31 XID_Start / XID_Continue predicates. */

#include "../include/unicode89.h"
#include <stddef.h>
#include "unicode89_priv.h"
#include <unicode89/identifier.h>

/* Binary search over sorted, disjoint inclusive ranges. */
static int in_ranges(const unicode89_priv_range *t, size_t n, unicode89_cp cp)
{
    size_t lo = 0, hi = n;
    while (lo < hi)
    {
        size_t mid = lo+(hi-lo)/2;
        if (cp < t[mid].lo)
            hi = mid;
        else if (cp > t[mid].hi)
            lo = mid+1;
        else
            return 1;
    }
    return 0;
}

int unicode89_identifier_xid_start(unicode89_cp cp)
{
    int sc;
    int r;

    sc = unicode89_is_scalar(cp);
    if (!sc)
    {
        return 0;
    }
    r = in_ranges(unicode89_priv_xid_start_ranges,
                  unicode89_priv_xid_start_count, cp);
    return r;
}

int unicode89_identifier_xid_continue(unicode89_cp cp)
{
    int sc;
    int r;

    sc = unicode89_is_scalar(cp);
    if (!sc)
    {
        return 0;
    }
    r = in_ranges(unicode89_priv_xid_cont_ranges, unicode89_priv_xid_cont_count,
                  cp);
    return r;
}
