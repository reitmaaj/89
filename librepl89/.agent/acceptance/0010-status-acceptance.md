# 0010 — status acceptance (CONVENTIONS.md section 14)

Run `just test` and `just check` in `librepl89`.

## Must exhibit

- A1. `REPL89_OK == 0` and every `repl89_status` failure is negative.
- A2. Every `repl89_status` enumerator carries an explicit numeric value.
- A3. `repl89_status_name()` returns `"OK"`, a stable failure token, and
      `"UNKNOWN"` for an unknown value; it is total and allocation-free.
- A4. `repl89_status_message()` returns non-NULL static text for every input.
- A5. `include/repl89/edit.h` and `include/repl89/history.h` exist, include
      `repl89.h`, and declare only their own additions.
- A6. `just check-error-convention --lib librepl89` reports
      `error-convention: ok` and `just api-convention` reports
      `api-convention: ok` with `layout=hier`.

## Must reject (unacceptable behavior)

- B1. A `repl89_status` failure with a positive value.
- B2. A `repl89_status` enumerator without an explicit value.
- B3. `repl89_status_name()` returning NULL for an unknown value.
- B4. A flat `include/repl89_ext.h` remaining after conversion.
- B5. `include/repl89.h` including an extension header.
