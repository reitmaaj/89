# librepl89 acceptance tests — terminal semantics

Additions to the renderer acceptance surface. They trace to
`.agent/testing/0005-terminal-semantics.md`.

## Must exhibit (exhibit)

- VT-27. A content repaint whose replacement ends at logical column `cols`
  MUST NOT emit a suffix erase at that endpoint; the final cell MUST survive
  on screen and the emulated cursor MUST rest on `cols - 1` with no pending
  wrap.
- VT-28. A primary prompt wider than the terminal MUST wrap like ordinary
  content; the region rows and cursor MUST reflect the wrapped prompt.
- VT-29. A continuation prompt wider than the terminal MUST wrap the same
  way.
- VT-30. Shrinking an N-row region to one row MUST erase every stale row and
  MUST NOT damage the first row below the old region.
- VT-31. Content repaint, resize repaint, and clear-and-redraw MUST bracket
  their output with hide-cursor then show-cursor sequences: the hide MUST
  precede the redraw's first printable byte and the show MUST follow its
  last byte, leaving the cursor visible when the sequence ends.
- VT-32. A failing repaint MUST still emit the show-cursor sequence (or
  report the first error with cursor state recoverable).
- VT-33. Every content and resize repaint MUST reach the sink as exactly one
  emission.
- VT-34. The renderer cluster width MUST follow the libunicode89 terminal
  cluster policy: text-default emoji + presentation selector, joined emoji,
  regional indicators, keycaps, and EAW W/F bases are two cells;
  combining-only clusters are zero cells.
- VT-35. The test VT emulator MUST model autowrap-pending: an exact-width
  write leaves the cursor on the final cell with wrap pending; the next
  printable consumes it; repositioning controls cancel it; erase-in-line
  while pending acts from the final cell.
- VT-36. `tty_leave` on an active session MUST emit a show-cursor sequence
  before restoring the terminal.
- EX-01. The exhaustive sweep (widths 1..12, prompt widths 0..cols+2, input
  widths 0..2*cols+2, every grapheme-boundary cursor, insert/delete-prev/
  delete-next/kill-begin/kill-end, resizes cols±1/cols±2, the mixed
  cluster alphabet) MUST show every repainted or resized screen and cursor
  equal to a fresh full draw of the same submission.

## Must reject / fail safely (reject)

- VT-37. A repaint MUST NOT erase the just-written final cell of an
  exact-width row (no suffix erase may follow a row ending at `cols`).
- VT-38. Prompt drawing MUST NOT leave the modeled layout diverged from the
  physical terminal: every prompt grapheme MUST pass through the same wrap
  rule as input clusters.
- VT-39. Cursor-only motion MUST remain cheap: `repl89_priv_render_cursor`
  MUST NOT emit hide/show sequences.
- VT-40. A redraw sequence MUST NOT end while the cursor is hidden: the
  show-cursor sequence MUST be the trailing boundary of the emitted bytes.
