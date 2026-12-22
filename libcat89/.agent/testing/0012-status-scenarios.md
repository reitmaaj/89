# 0012 — status scenarios (CONVENTIONS.md section 14)

## SCENARIO CAT-STATUS-1 — signed partition

GIVEN a fallible libcat89 operation
WHEN it succeeds THEN it returns `CAT89_OK`, which is zero
AND a lookup with no match returns the positive ordinary outcome
    `CAT89_NOT_FOUND`
AND WHEN it fails THEN it returns a negative `cat89_status`.

## SCENARIO CAT-STATUS-2 — explicit stable values

GIVEN the public `cat89_status` enum
WHEN it is inspected
THEN every enumerator carries an explicit numeric value
AND `CAT89_OK` is zero, `CAT89_NOT_FOUND` is positive, and every failure is
    negative.

## SCENARIO CAT-STATUS-3 — inspection functions are total

GIVEN `cat89_status_name` and `cat89_status_message`
WHEN they receive a known or unknown value
THEN each returns a non-NULL pointer to immutable static storage
AND `cat89_status_name` returns the stable uppercase token for known values
    and `"UNKNOWN"` otherwise.

## SCENARIO CAT-STATUS-4 — portable profile

GIVEN libcat89 declares the portable status profile
WHEN any operation runs
THEN the library neither reads nor writes `errno`.
