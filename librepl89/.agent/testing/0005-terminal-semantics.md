# librepl89 testing scenarios — terminal semantics

## 0019 — Right-edge repaint preservation
SCENARIO repainting a row that ends exactly at the right margin preserves the
    final cell
GIVEN a terminal of width `cols` and a repaint whose replacement text ends at
    logical column `cols`
WHEN the repaint sequence is emitted and executed by a real autowrap terminal
THEN no suffix-erase sequence acts from the final cell, the final character
    remains on screen, the physical cursor rests on column `cols - 1`, and no
    pending-wrap state survives the repaint.

## 0020 — Prompt wrapping
SCENARIO prompts follow the same cell/wrap machine as input
GIVEN a primary prompt or continuation prompt whose display width equals or
    exceeds the terminal width
WHEN the renderer draws or repaints
THEN the prompt wraps exactly like input clusters, the region's rows and
    cursor reflect the wrapped prompt, and the physical screen matches the
    modeled layout.

## 0021 — Complete stale-row clearing
SCENARIO every stale row is erased without touching the row below
GIVEN an old rendering of N > 1 rows replaced by one row
WHEN the repaint runs
THEN all N - 1 stale rows are erased, the replacement row shows the new
    content, and application-owned material in the first row below the old
    region is preserved.

## 0022 — Cursor invisibility during redraw
SCENARIO the hardware cursor is hidden while a region is repainted
GIVEN a content repaint, a resize repaint, or a clear-and-redraw
WHEN the emitted bytes execute on a terminal
THEN a hide-cursor sequence precedes the redraw's first printable byte, a
    show-cursor sequence follows its last byte, and the cursor is visible
    when the sequence ends.

## 0023 — Exception-safe cursor restoration
SCENARIO the cursor is shown again even when painting fails
GIVEN a repaint whose sink reports an error mid-sequence
WHEN the renderer finishes
THEN a show-cursor sequence is still emitted (or the error is reported with
    the cursor state recoverable), and the reported status is the first
    failure, never silently swallowed.

## 0024 — Buffered repaint
SCENARIO a repaint reaches the sink as one write
GIVEN any content or resize repaint
WHEN the renderer runs
THEN the hide cursor, cursor motion, replacement text, erasures, and final
    cursor placement are delivered to the sink in a single emission.

## 0025 — Terminal grapheme-width policy
SCENARIO cluster widths match mainstream terminals
GIVEN clusters with text-default emoji plus a presentation selector, emoji
    joiners, regional indicators, keycaps, East Asian W/F bases, and
    combining-only clusters
WHEN the renderer measures them
THEN the widths match the libunicode89 terminal cluster policy: two cells for
    emoji presentation, joined emoji, regional indicators, keycaps, and
    wide/fullwidth bases; zero for combining-only clusters.

## 0026 — Emulator autowrap-pending
SCENARIO the test emulator models deferred wrap
GIVEN a write that fills the final column
WHEN further bytes execute
THEN the cursor stays on column `cols - 1` with wrap pending, the next
    printable consumes the pending wrap onto a new row, cursor-repositioning
    controls cancel the pending wrap, and an erase-in-line while pending acts
    from the final cell.

## 0027 — Cursor shown on session leave
SCENARIO leaving the session never leaves the cursor hidden
GIVEN an active raw session
WHEN the session leaves
THEN a show-cursor sequence is emitted defensively before the terminal is
    restored.
