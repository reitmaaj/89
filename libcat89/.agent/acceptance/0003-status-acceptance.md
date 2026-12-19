# 0003 — status acceptance (CONVENTIONS.md section 14)

Run `just test`, `just green`, and `just error-convention` in `libcat89`.

## Must exhibit

- A1. `CAT89_OK == 0`, `CAT89_NOT_FOUND > 0`, and every `cat89_status`
      failure is negative.
- A2. Every `cat89_status` enumerator carries an explicit numeric value.
- A3. `cat89_status_name()` returns stable uppercase tokens (`"OK"`,
      `"NOT_FOUND"`, `"INVALID"`, ...) and `"UNKNOWN"` for an unknown value;
      it is total and allocation-free.
- A4. `cat89_status_message()` returns non-NULL static text for every input.
- A5. `just check-error-convention --lib libcat89` reports
      `error-convention: ok`.

## Must reject (unacceptable behavior)

- B1. A failure with a positive value, or `CAT89_NOT_FOUND` with a negative
      value.
- B2. A `cat89_status` enumerator without an explicit value.
- B3. `cat89_status_name()` returning NULL for an unknown value.
- B4. Any `errno` read or write in the library.

## Hierarchical layout

The 1020-line flat `include/cat89_ext.h` has been split into
`include/cat89/<name>.h` (one header per symbol namespace) and the flat
header is gone. The status conversion and the layout migration are both
complete.
