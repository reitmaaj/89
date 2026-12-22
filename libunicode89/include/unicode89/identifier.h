#ifndef UNICODE89_IDENTIFIER_H
#define UNICODE89_IDENTIFIER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <unicode89.h>

/* UAX #31 identifier and pattern properties. */
int unicode89_identifier_xid_start(unicode89_cp cp);
int unicode89_identifier_xid_continue(unicode89_cp cp);

int unicode89_identifier_id_start(unicode89_cp cp);
int unicode89_identifier_id_continue(unicode89_cp cp);

int unicode89_identifier_default_ignorable(unicode89_cp cp);
int unicode89_identifier_pattern_syntax(unicode89_cp cp);
int unicode89_identifier_pattern_whitespace(unicode89_cp cp);
int unicode89_identifier_join_control(unicode89_cp cp);

/* Sorted, disjoint inclusive scalar ranges for the eight UAX #31
   predicates above. Counts and endpoints are from the pinned Unicode
   data. No allocation, no copying of whole tables, no private ABI.
   count: zero for an unknown property.
   range: UNICODE89_ERANGE for an out-of-range index,
   UNICODE89_EINVAL for invalid property or output pointers.
   Outputs remain unchanged on error. */
typedef enum unicode89_identifier_property {
    UNICODE89_IDENTIFIER_XID_START = 0,
    UNICODE89_IDENTIFIER_XID_CONTINUE,
    UNICODE89_IDENTIFIER_ID_START,
    UNICODE89_IDENTIFIER_ID_CONTINUE,
    UNICODE89_IDENTIFIER_DEFAULT_IGNORABLE,
    UNICODE89_IDENTIFIER_PATTERN_SYNTAX,
    UNICODE89_IDENTIFIER_PATTERN_WHITESPACE,
    UNICODE89_IDENTIFIER_JOIN_CONTROL
} unicode89_identifier_property;

size_t unicode89_identifier_range_count(unicode89_identifier_property property);
unicode89_status unicode89_identifier_range(unicode89_identifier_property property,
    size_t index, unicode89_cp *lo, unicode89_cp *hi);

#ifdef __cplusplus
}
#endif

#endif /* UNICODE89_IDENTIFIER_H */
