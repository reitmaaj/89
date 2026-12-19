# 0004 — status and header scenarios (CONVENTIONS.md section 14)

## SCENARIO RP-STATUS-1 — signed partition

GIVEN a fallible librepl89 operation
WHEN it succeeds THEN it returns `REPL89_OK`, which is zero
AND WHEN it fails THEN it returns a negative `repl89_status`.

## SCENARIO RP-STATUS-2 — explicit stable values

GIVEN the public `repl89_status` enum
WHEN it is inspected
THEN every enumerator carries an explicit numeric value
AND `REPL89_OK` is zero and every failure is negative.

## SCENARIO RP-STATUS-3 — inspection functions are total

GIVEN `repl89_status_name` and `repl89_status_message`
WHEN they receive a known or unknown value
THEN each returns a non-NULL pointer to immutable static storage
AND `repl89_status_name` returns the stable token for known values and
    `"UNKNOWN"` otherwise.

## SCENARIO RP-HEADER-1 — named extensions

GIVEN the optional editing and history extensions
WHEN a consumer includes `repl89/edit.h` or `repl89/history.h`
THEN each includes `repl89.h` and declares only its `repl89_edit_*` or
    `repl89_history_*` additions
AND `repl89.h` includes neither extension.

## SCENARIO RP-STATUS-4 — portable profile

GIVEN librepl89 declares the portable status profile
WHEN any operation runs
THEN the library neither reads nor writes `errno`.
