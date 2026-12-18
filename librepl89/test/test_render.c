#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "repl89_priv.h"
#include "test.h"
#include "unicode89.h"
#include "vt.h"
#include <unicode89/grapheme.h>

typedef struct capture
{
    char buf[8192];
    size_t len;
    int emits;
} capture;

static void set_text(repl89_priv_edit *e, const char *text, size_t cursor);

static int cap_emit(void *ctx, const char *p, size_t n)
{
    capture *c;

    c = (capture *)ctx;
    if (c->len + n > sizeof c->buf)
    {
        return -1;
    }
    memcpy(c->buf + c->len, p, n);
    c->len = c->len + n;
    c->emits = c->emits + 1;
    return 0;
}

static int contains(const char *hay, size_t n, const char *needle)
{
    size_t m;
    size_t i;

    m = strlen(needle);
    if (m > n)
    {
        return 0;
    }
    for (i = 0; i + m <= n; ++i)
    {
        if (memcmp(hay + i, needle, m) == 0)
        {
            return 1;
        }
    }
    return 0;
}

static int find_at(const char *hay, size_t n, const char *needle)
{
    size_t m;
    size_t i;

    m = strlen(needle);
    if (m > n)
    {
        return -1;
    }
    for (i = 0; i + m <= n; ++i)
    {
        if (memcmp(hay + i, needle, m) == 0)
        {
            return (int)i;
        }
    }
    return -1;
}

static void repaint_matches_draw(const char *old_text, size_t old_cursor,
                                 const char *new_text, size_t new_cursor,
                                 unsigned int cols, const char *what)
{
    repl89_priv_edit e;
    capture cap;
    repl89_priv_sink sink;
    repl89_priv_region r1;
    repl89_priv_region r2;
    vt_screen got;
    vt_screen want;
    char a[256];
    char b[256];
    char ctx[96];
    unsigned int i;

    sprintf(ctx, "%s", what);
    repl89_priv_edit_init(&e);
    cap.len = 0;
    sink.ctx = &cap;
    sink.emit = cap_emit;
    set_text(&e, old_text, old_cursor);
    vt_init(&got);
    rp_check_ctx(repl89_priv_render_draw(&e, "> ", "... ", cols, 8, &sink,
                                         &r1) == REPL89_OK,
                 "rp old draw", ctx);
    vt_feed(&got, cap.buf, cap.len);

    cap.len = 0;
    set_text(&e, new_text, new_cursor);
    rp_check_ctx(repl89_priv_render_content(&e, "> ", "... ", cols, 8, &sink,
                                            &r1, &r2) == REPL89_OK,
                 "rp repaint", ctx);
    vt_feed(&got, cap.buf, cap.len);

    cap.len = 0;
    vt_init(&want);
    rp_check_ctx(repl89_priv_render_draw(&e, "> ", "... ", cols, 8, &sink,
                                         &r2) == REPL89_OK,
                 "rp fresh draw", ctx);
    vt_feed(&want, cap.buf, cap.len);

    for (i = 0; i < 6; i++)
    {
        vt_row_text(&got, i, a, sizeof a);
        vt_row_text(&want, i, b, sizeof b);
        rp_check_ctx(strcmp(a, b) == 0, "rp rows match", ctx);
    }
    rp_check_ctx(got.row == want.row, "rp cursor row", ctx);
    rp_check_ctx(got.col == want.col, "rp cursor col", ctx);
    repl89_priv_edit_free(&e);
}

static void test_repaint(void)
{
    repl89_priv_edit e;
    capture cap;
    repl89_priv_sink sink;
    repl89_priv_region r1;
    repl89_priv_region r2;
    repl89_priv_region r3;
    vt_screen scr;
    char row0[256];
    char row1[256];
    int at;

    repl89_priv_edit_init(&e);
    cap.len = 0;
    sink.ctx = &cap;
    sink.emit = cap_emit;

    /* VT-23: shrink from three rows to one clears the stale rows */
    set_text(&e, "abcd\nef", 7);
    vt_init(&scr);
    rp_check(repl89_priv_render_draw(&e, "> ", "", 5, 8, &sink, &r1) ==
                 REPL89_OK,
             "RP-01 draw");
    vt_feed(&scr, cap.buf, cap.len);
    rp_check(r1.rows == 3, "RP-01 old rows");

    cap.len = 0;
    set_text(&e, "xy", 2);
    rp_check(repl89_priv_render_content(&e, "> ", "", 5, 8, &sink, &r1, &r2) ==
                 REPL89_OK,
             "RP-01 repaint");
    vt_feed(&scr, cap.buf, cap.len);
    vt_row_text(&scr, 0, row0, sizeof row0);
    vt_row_text(&scr, 1, row1, sizeof row1);
    rp_check(strcmp(row0, "> xy") == 0, "RP-01 row0");
    rp_check(strcmp(row1, "") == 0, "RP-01 stale cleared");
    rp_check(scr.row == 0 && scr.col == 4, "RP-01 cursor");
    rp_check(contains(cap.buf, cap.len, "\x1b[2K") == 1, "RP-01 stale erase");
    rp_check(contains(cap.buf, cap.len, "\x1b[K") == 1, "RP-01 suffix erase");

    /* VT-22: a same-height repaint writes before it erases */
    cap.len = 0;
    set_text(&e, "abc", 3);
    rp_check(repl89_priv_render_content(&e, "> ", "", 6, 8, &sink, &r2, &r3) ==
                 REPL89_OK,
             "RP-02 repaint");
    at = find_at(cap.buf, cap.len, "\x1b[K");
    rp_check(at > 0, "RP-02 suffix erase present");
    rp_check(find_at(cap.buf, cap.len, "\x1b[2K") == -1, "RP-02 no full clear");
    rp_check(find_at(cap.buf, cap.len, "abc") < at, "RP-02 write before erase");

    repaint_matches_draw("abc", 3, "abd", 3, 20, "RP-03 same row");
    repaint_matches_draw("abcd\nef", 6, "x", 1, 5, "RP-04 shrink");
    repaint_matches_draw("x", 1, "abcdefghij", 10, 5, "RP-05 grow");
    repaint_matches_draw("abcdefgh", 8, "ab", 2, 5, "RP-06 rewrap");
    repaint_matches_draw("ab\ncd", 5, "ab\ncd", 2, 20, "RP-07 cursor back");
    repaint_matches_draw("a\nb\nc", 5, "a\nb\nc\nd", 7, 20, "RP-08 add row");

    repl89_priv_edit_free(&e);
}

static void test_cursor_render(void)
{
    capture cap;
    repl89_priv_sink sink;
    repl89_priv_region oldr;
    repl89_priv_region newr;

    cap.len = 0;
    sink.ctx = &cap;
    sink.emit = cap_emit;

    oldr.cols = 10;
    oldr.rows = 3;
    oldr.cursor_row = 2;
    oldr.cursor_col = 5;
    oldr.end_row = 2;
    oldr.end_col = 5;

    /* VT-20: up and back */
    newr = oldr;
    newr.cursor_row = 1;
    newr.cursor_col = 2;
    rp_check(repl89_priv_render_cursor(&sink, &oldr, &newr) == REPL89_OK,
             "VT-20 ok");
    rp_check(cap.len > 0, "VT-20 emitted");
    rp_check(rp_only_motion(cap.buf, cap.len) == 1, "VT-20 motion only");
    rp_check(contains(cap.buf, cap.len, "\x1b[1A") == 1, "VT-20 up");
    rp_check(contains(cap.buf, cap.len, "\x1b[2C") == 1, "VT-20 fwd");

    /* VT-20: down and forward */
    cap.len = 0;
    newr = oldr;
    newr.cursor_row = 4;
    newr.cursor_col = 7;
    rp_check(repl89_priv_render_cursor(&sink, &oldr, &newr) == REPL89_OK,
             "VT-20b ok");
    rp_check(rp_only_motion(cap.buf, cap.len) == 1, "VT-20b motion only");
    rp_check(contains(cap.buf, cap.len, "\x1b[2B") == 1, "VT-20b down");
    rp_check(contains(cap.buf, cap.len, "\x1b[7C") == 1, "VT-20b fwd");

    /* VT-20: same row to column 0 is a bare CR */
    cap.len = 0;
    newr = oldr;
    newr.cursor_col = 0;
    rp_check(repl89_priv_render_cursor(&sink, &oldr, &newr) == REPL89_OK,
             "VT-20c ok");
    rp_check(cap.len == 1 && cap.buf[0] == '\r', "VT-20c CR only");

    /* VT-21: identical positions emit nothing */
    cap.len = 0;
    rp_check(repl89_priv_render_cursor(&sink, &oldr, &oldr) == REPL89_OK,
             "VT-21 ok");
    rp_check(cap.len == 0, "VT-21 nothing");
}

static void render(const repl89_priv_edit *e, const char *prompt,
                   const char *cont, unsigned int cols, unsigned int tab,
                   vt_screen *scr, repl89_priv_region *reg)
{
    capture cap;
    repl89_priv_sink sink;
    repl89_status err;

    cap.len = 0;
    sink.ctx = &cap;
    sink.emit = cap_emit;
    vt_init(scr);
    vt_set_cols(scr, cols);
    err = repl89_priv_render_draw(e, prompt, cont, cols, tab, &sink, reg);
    rp_check(err == REPL89_OK, "render returns OK");
    vt_feed(scr, cap.buf, cap.len);
}

static void expect_row(const vt_screen *s, unsigned int row, const char *text,
                       const char *what)
{
    char got[512];
    char ctx[96];

    sprintf(ctx, "%s", what);
    vt_row_text(s, row, got, sizeof got);
    rp_check_ctx(strcmp(got, text) == 0, "row text", ctx);
}

static void expect_cursor(const vt_screen *s, unsigned int row,
                          unsigned int col, const char *what)
{
    char ctx[96];

    sprintf(ctx, "%s", what);
    rp_check_ctx(s->row == row, "cursor row", ctx);
    rp_check_ctx(s->col == col, "cursor col", ctx);
}

static void set_text(repl89_priv_edit *e, const char *text, size_t cursor)
{
    repl89_priv_edit_reset(e);
    rp_check(repl89_priv_edit_insert(e, text, strlen(text)) == REPL89_OK,
             "setup");
    e->cursor = cursor;
}

static void layout_case(const repl89_priv_edit *e, const char *prompt,
                        const char *cont, unsigned int cols, unsigned int tab,
                        int dir, unsigned int want, int want_in_range,
                        size_t want_target, unsigned int want_col,
                        const char *what)
{
    repl89_priv_vmove vm;
    char ctx[96];

    sprintf(ctx, "%s", what);
    repl89_priv_layout_vertical(e, prompt, cont, cols, tab, dir, want, &vm);
    rp_check_ctx(vm.in_range == want_in_range, "vm in range", ctx);
    if (want_in_range && vm.in_range)
    {
        rp_check_ctx(vm.target == want_target, "vm target", ctx);
        rp_check_ctx(vm.target_col == want_col, "vm target col", ctx);
        rp_check_ctx(
            unicode89_grapheme_boundary((const unsigned char *)e->buf.data,
                                        e->buf.len, vm.target) == 1,
            "vm target boundary", ctx);
    }
}

static void test_vertical_layout(void)
{
    repl89_priv_edit e;

    repl89_priv_edit_init(&e);

    /* VM-01/VM-06: soft wrapping */
    set_text(&e, "abcdefghijk", 7);
    layout_case(&e, "", "", 5, 8, -1, 2, 1, 2, 2, "VM-01 up");
    layout_case(&e, "", "", 5, 8, 1, 2, 1, 11, 1, "VM-01 down");
    layout_case(&e, "", "", 5, 8, -1, REPL89_PRIV_WANT_CURSOR, 1, 2, 2,
                "VM-01 up cursor col");
    set_text(&e, "abc", 3);
    layout_case(&e, "", "", 5, 8, -1, 0, 0, 0, 0, "VM-06 up oob");
    layout_case(&e, "", "", 5, 8, 1, 0, 0, 0, 0, "VM-06 down oob");

    /* VM-02: logical newlines */
    set_text(&e, "abc\ndef", 7);
    layout_case(&e, "", "", 20, 8, -1, 3, 1, 3, 3, "VM-02 up line");

    /* VM-03: short intervening line keeps the preferred column */
    set_text(&e, "abcdef\nx\nabcdef", 15);
    layout_case(&e, "", "", 20, 8, -1, 6, 1, 8, 1, "VM-03 clamp");
    layout_case(&e, "", "", 20, 8, -1, REPL89_PRIV_WANT_CURSOR, 1, 8, 1,
                "VM-03 clamp cursor col");

    /* VM-04: wide clusters */
    set_text(&e, "\xE4\xB8\xAD\xE4\xB8\xAD\xE4\xB8\xAD", 9);
    layout_case(&e, "", "", 4, 8, -1, 2, 1, 3, 2, "VM-04 wide");

    /* VM-05: tab stops */
    set_text(&e, "a\nb\tc", 5);
    layout_case(&e, "", "", 20, 4, -1, 5, 1, 1, 1, "VM-05 tab up");
    set_text(&e, "a\nb\tc", 1);
    layout_case(&e, "", "", 20, 4, 1, 5, 1, 5, 5, "VM-05 tab down");

    /* VM-07: empty lines and trailing LF */
    set_text(&e, "a\n\nb", 4);
    layout_case(&e, "", "", 20, 8, -1, 1, 1, 2, 0, "VM-07 empty line");
    set_text(&e, "a\n", 2);
    layout_case(&e, "> ", "... ", 20, 8, -1, 2, 1, 0, 2, "VM-07 trailing lf");

    repl89_priv_edit_free(&e);
}

static void test_layout_edges(void)
{
    repl89_priv_edit e;
    repl89_priv_region reg;

    repl89_priv_edit_init(&e);

    /* VT-24: exact right edge leaves the logical column at cols */
    set_text(&e, "abcd", 4);
    repl89_priv_layout(&e, "", "", 4, 8, &reg);
    rp_check(reg.cols == 4, "LE-01 cols");
    rp_check(reg.rows == 1, "LE-01 rows");
    rp_check(reg.cursor_row == 0, "LE-01 cursor row");
    rp_check(reg.cursor_col == 4, "LE-01 cursor col");
    rp_check(reg.end_col == 4, "LE-01 end col");

    /* VT-25: cursor before the wrapping atom lands on the next row */
    set_text(&e, "abcde", 4);
    repl89_priv_layout(&e, "", "", 4, 8, &reg);
    rp_check(reg.rows == 2, "LE-02 rows");
    rp_check(reg.cursor_row == 1, "LE-02 cursor row");
    rp_check(reg.cursor_col == 0, "LE-02 cursor col");

    /* cursor after the wrapped atom */
    set_text(&e, "abcde", 5);
    repl89_priv_layout(&e, "", "", 4, 8, &reg);
    rp_check(reg.cursor_row == 1, "LE-03 cursor row");
    rp_check(reg.cursor_col == 1, "LE-03 cursor col");

    /* VT-25: cursor before LF stays at the end of the preceding row */
    set_text(&e, "abc\ndef", 3);
    repl89_priv_layout(&e, "", "", 3, 8, &reg);
    rp_check(reg.cursor_row == 0, "LE-04 cursor row");
    rp_check(reg.cursor_col == 3, "LE-04 cursor col");

    /* cursor after LF belongs to the next row */
    set_text(&e, "abc\ndef", 4);
    repl89_priv_layout(&e, "", "", 3, 8, &reg);
    rp_check(reg.cursor_row == 1, "LE-05 cursor row");
    rp_check(reg.cursor_col == 0, "LE-05 cursor col");

    /* wide grapheme wraps whole; cursor before it follows the wrap */
    set_text(&e, "abc\xE4\xB8\xAD", 3);
    repl89_priv_layout(&e, "", "", 4, 8, &reg);
    rp_check(reg.rows == 2, "LE-06 rows");
    rp_check(reg.cursor_row == 1, "LE-06 cursor row");
    rp_check(reg.cursor_col == 0, "LE-06 cursor col");

    /* wide grapheme filling the edge exactly stays on the row */
    set_text(&e, "ab\xE4\xB8\xAD", 5);
    repl89_priv_layout(&e, "", "", 4, 8, &reg);
    rp_check(reg.rows == 1, "LE-07 rows");
    rp_check(reg.cursor_col == 4, "LE-07 cursor col");

    repl89_priv_edit_free(&e);
}

static void test_physical_edge(void)
{
    repl89_priv_edit e;
    vt_screen scr;
    repl89_priv_region reg;

    repl89_priv_edit_init(&e);

    /* VT-26: logical column 4 at width 4 emits motion to physical cell 3 */
    set_text(&e, "abcd", 4);
    render(&e, "", "", 4, 8, &scr, &reg);
    expect_row(&scr, 0, "abcd", "VT-26 row");
    rp_check(reg.end_col == 4, "VT-26 logical end");
    expect_cursor(&scr, 0, 3, "VT-26 physical cursor");

    repl89_priv_edit_free(&e);
}

static void reflow_case(const char *text, size_t cursor, unsigned int old_cols,
                        unsigned int new_cols, unsigned int tab,
                        unsigned int want_rows, unsigned int want_cursor_row,
                        unsigned int want_cursor_col, const char *what)
{
    repl89_priv_edit e;
    repl89_priv_reflow rf;
    char ctx[96];

    sprintf(ctx, "%s", what);
    repl89_priv_edit_init(&e);
    set_text(&e, text, cursor);
    repl89_priv_layout_reflow(&e, "", "", old_cols, new_cols, tab, &rf);
    rp_check_ctx(rf.rows == want_rows, "RF rows", ctx);
    rp_check_ctx(rf.cursor_row == want_cursor_row, "RF cursor row", ctx);
    rp_check_ctx(rf.cursor_col == want_cursor_col, "RF cursor col", ctx);
    rp_check_ctx(rf.rows >= 1, "RF has a row", ctx);
    rp_check_ctx(rf.cursor_row < rf.rows, "RF cursor in range", ctx);
    rp_check_ctx(rf.cursor_col <= new_cols, "RF col in range", ctx);
    repl89_priv_edit_free(&e);
}

static void test_reflow(void)
{
    reflow_case("abc", 3, 3, 3, 8, 1, 0, 3, "RF-01");
    reflow_case("abc", 3, 3, 6, 8, 1, 0, 3, "RF-02");
    reflow_case("abc", 3, 3, 2, 8, 2, 1, 1, "RF-03");
    reflow_case("abcd", 3, 4, 4, 8, 1, 0, 3, "RF-04");
    reflow_case("abcde", 4, 5, 4, 8, 2, 1, 0, "RF-05");
    reflow_case("abcd", 4, 4, 4, 8, 1, 0, 4, "RF-06");
    reflow_case("abcd\nefgh", 5, 4, 4, 8, 2, 1, 0, "RF-07");
    reflow_case("abc\xE4\xB8\xAD", 6, 5, 4, 8, 2, 1, 2, "RF-08");
    reflow_case("ab\xE4\xB8\xAD", 2, 4, 3, 8, 2, 1, 0, "RF-09");
    reflow_case("ab\xE4\xB8\xAD", 5, 4, 4, 8, 1, 0, 4, "RF-10");
    reflow_case("a\t", 2, 4, 4, 4, 1, 0, 4, "RF-11");
    reflow_case("ab\t", 2, 4, 3, 4, 2, 0, 2, "RF-12");
    reflow_case("abc\ndef", 3, 3, 3, 8, 2, 0, 3, "RF-13");
    reflow_case("abc\ndef", 4, 3, 3, 8, 2, 1, 0, "RF-14");
    reflow_case("abcd\nefgh", 9, 4, 2, 8, 4, 3, 2, "RF-15");
    reflow_case("ab\ncd", 5, 2, 8, 8, 2, 1, 2, "RF-16");
    reflow_case("abcde\nxy", 7, 5, 3, 8, 3, 2, 1, "RF-17");
    reflow_case("\nabc", 4, 4, 2, 8, 3, 2, 1, "RF-18");
}

static void test_redraw(void)
{
    repl89_priv_edit e;
    capture cap;
    repl89_priv_sink sink;
    repl89_priv_region r1;
    repl89_priv_region r2;
    vt_screen first;
    vt_screen redrawn;
    char t1[256];
    char t2[256];
    unsigned int i;

    repl89_priv_edit_init(&e);
    set_text(&e, "abc\ndefgh", 5);
    cap.len = 0;
    sink.ctx = &cap;
    sink.emit = cap_emit;
    vt_init(&first);
    rp_check(repl89_priv_render_draw(&e, "> ", "... ", 5, 8, &sink, &r1) ==
                 REPL89_OK,
             "redraw draw 1");
    vt_feed(&first, cap.buf, cap.len);
    repl89_priv_render_clear(&sink, &r1);
    rp_check(repl89_priv_render_draw(&e, "> ", "... ", 5, 8, &sink, &r2) ==
                 REPL89_OK,
             "redraw draw 2");
    vt_init(&redrawn);
    vt_feed(&redrawn, cap.buf, cap.len);
    for (i = 0; i < r2.rows; i++)
    {
        vt_row_text(&first, i, t1, sizeof t1);
        vt_row_text(&redrawn, i, t2, sizeof t2);
        rp_check(strcmp(t1, t2) == 0, "redraw rows match");
    }
    rp_check(first.row == redrawn.row, "redraw cursor row");
    rp_check(first.col == redrawn.col, "redraw cursor col");
    repl89_priv_edit_free(&e);
}

static void test_vt_autowrap_pending(void)
{
    vt_screen s;

    vt_init(&s);
    vt_set_cols(&s, 4);

    vt_feed(&s, "abcd", 4);

    expect_row(&s, 0, "abcd", "AW-01 full row");
    expect_cursor(&s, 0, 3, "AW-01 cursor on final cell");
    rp_check(s.wrap_pending == 1, "AW-01 wrap pending");

    /* The next printable character triggers the deferred wrap. */
    vt_feed(&s, "e", 1);

    expect_row(&s, 0, "abcd", "AW-01 row0");
    expect_row(&s, 1, "e", "AW-01 row1");
    expect_cursor(&s, 1, 1, "AW-01 cursor after wrap");
    rp_check(s.wrap_pending == 0, "AW-01 wrap consumed");
}

static void test_vt_erase_while_wrap_pending(void)
{
    vt_screen s;

    vt_init(&s);
    vt_set_cols(&s, 4);

    vt_feed(&s, "abcd", 4);
    rp_check(s.wrap_pending == 1, "AW-02 setup");

    vt_feed(&s, "\x1b[K", 3);

    expect_row(&s, 0, "abc", "AW-02 erase final cell");
    expect_cursor(&s, 0, 3, "AW-02 cursor");
}

static void test_exact_width_repaint(void)
{
    repl89_priv_edit e;
    repl89_priv_sink sink;
    repl89_priv_region oldr;
    repl89_priv_region newr;
    capture cap;
    vt_screen scr;

    repl89_priv_edit_init(&e);

    cap.len = 0;
    sink.ctx = &cap;
    sink.emit = cap_emit;

    vt_init(&scr);
    vt_set_cols(&scr, 4);

    /* Establish a shorter old rendering. */
    set_text(&e, "abc", 3);
    rp_check(repl89_priv_render_draw(&e, "", "", 4, 8, &sink, &oldr) ==
                 REPL89_OK,
             "EW-01 initial draw");
    vt_feed(&scr, cap.buf, cap.len);
    expect_row(&scr, 0, "abc", "EW-01 initial row");

    /*
     * Repaint to exactly four cells.
     *
     * After 'd' the terminal enters autowrap-pending with its physical
     * cursor on cell 3. CSI K must therefore act from cell 3, not from an
     * imaginary column 4.
     */
    cap.len = 0;
    set_text(&e, "abcd", 4);
    rp_check(repl89_priv_render_content(&e, "", "", 4, 8, &sink, &oldr,
                                        &newr) == REPL89_OK,
             "EW-01 repaint");
    vt_feed(&scr, cap.buf, cap.len);

    expect_row(&scr, 0, "abcd", "EW-01 exact-width row");
    expect_cursor(&scr, 0, 3, "EW-01 cursor");
    rp_check(scr.wrap_pending == 0, "EW-01 no pending wrap at rest");

    repl89_priv_edit_free(&e);
}

static void test_prompt_overflow(void)
{
    repl89_priv_edit e;
    vt_screen scr;
    repl89_priv_region reg;

    repl89_priv_edit_init(&e);

    set_text(&e, "x", 1);
    render(&e, "abcde", "", 4, 8, &scr, &reg);

    /*
     * Correct terminal result:
     *
     *     abcd
     *     ex
     *
     * The prompt itself wraps once; input continues immediately after it.
     */
    expect_row(&scr, 0, "abcd", "PO-01 row0");
    expect_row(&scr, 1, "ex", "PO-01 row1");
    expect_cursor(&scr, 1, 2, "PO-01 cursor");

    rp_check(reg.rows == 2, "PO-01 region rows");
    rp_check(reg.cursor_row == 1, "PO-01 logical cursor row");
    rp_check(reg.cursor_col == 2, "PO-01 logical cursor col");

    repl89_priv_edit_free(&e);
}

static void test_continuation_prompt_overflow(void)
{
    repl89_priv_edit e;
    vt_screen scr;
    repl89_priv_region reg;

    repl89_priv_edit_init(&e);

    set_text(&e, "a\nx", 3);
    render(&e, "", "abcde", 4, 8, &scr, &reg);

    expect_row(&scr, 0, "a", "PO-02 row0");
    expect_row(&scr, 1, "abcd", "PO-02 row1");
    expect_row(&scr, 2, "ex", "PO-02 row2");
    expect_cursor(&scr, 2, 2, "PO-02 cursor");

    repl89_priv_edit_free(&e);
}

static void test_stale_rows_all_cleared(void)
{
    static const char restore[] = "\x1b[1A\r\x1b[3C";
    repl89_priv_edit e;
    repl89_priv_sink sink;
    repl89_priv_region oldr;
    repl89_priv_region newr;
    capture cap;
    vt_screen scr;

    repl89_priv_edit_init(&e);

    cap.len = 0;
    sink.ctx = &cap;
    sink.emit = cap_emit;

    vt_init(&scr);
    vt_set_cols(&scr, 4);

    /* Three fully occupied rows. */
    set_text(&e, "abcdefghijkl", 12);
    rp_check(repl89_priv_render_draw(&e, "", "", 4, 8, &sink, &oldr) ==
                 REPL89_OK,
             "SR-01 old draw");
    vt_feed(&scr, cap.buf, cap.len);

    expect_row(&scr, 0, "abcd", "SR-01 old row0");
    expect_row(&scr, 1, "efgh", "SR-01 old row1");
    expect_row(&scr, 2, "ijkl", "SR-01 old row2");
    rp_check(oldr.rows == 3, "SR-01 three old rows");

    /*
     * Put application-owned material immediately below the edit region.
     * Repainting must not erase it.
     */
    vt_feed(&scr, "\r\nKEEP", 6);
    expect_row(&scr, 3, "KEEP", "SR-01 guard setup");

    /*
     * Restore the cursor to the renderer-recorded position before repaint.
     * The renderer contract requires that starting position.
     */
    vt_feed(&scr, restore, sizeof restore - 1);

    cap.len = 0;
    set_text(&e, "x", 1);
    rp_check(repl89_priv_render_content(&e, "", "", 4, 8, &sink, &oldr,
                                        &newr) == REPL89_OK,
             "SR-01 repaint");
    vt_feed(&scr, cap.buf, cap.len);

    expect_row(&scr, 0, "x", "SR-01 replacement");
    expect_row(&scr, 1, "", "SR-01 stale row1");
    expect_row(&scr, 2, "", "SR-01 stale row2");
    expect_row(&scr, 3, "KEEP", "SR-01 row below preserved");
    expect_cursor(&scr, 0, 1, "SR-01 final cursor");

    rp_check(newr.rows == 1, "SR-01 new rows");

    repl89_priv_edit_free(&e);
}

static void test_cursor_hide_brackets(void)
{
    static const char hide[] = "\x1b[?25l";
    static const char show[] = "\x1b[?25h";
    repl89_priv_edit e;
    repl89_priv_sink sink;
    repl89_priv_region oldr;
    repl89_priv_region newr;
    capture cap;
    vt_screen scr;
    int at_hide;
    int at_show;
    int at_text;

    repl89_priv_edit_init(&e);

    cap.len = 0;
    sink.ctx = &cap;
    sink.emit = cap_emit;

    vt_init(&scr);
    vt_set_cols(&scr, 8);

    set_text(&e, "abc", 3);
    rp_check(repl89_priv_render_draw(&e, "> ", "", 8, 8, &sink, &oldr) ==
                 REPL89_OK,
             "CB-01 draw");
    vt_feed(&scr, cap.buf, cap.len);

    cap.len = 0;
    set_text(&e, "abcd", 4);
    rp_check(repl89_priv_render_content(&e, "> ", "", 8, 8, &sink, &oldr,
                                        &newr) == REPL89_OK,
             "CB-01 repaint");
    vt_feed(&scr, cap.buf, cap.len);

    at_hide = find_at(cap.buf, cap.len, hide);
    at_show = find_at(cap.buf, cap.len, show);
    at_text = find_at(cap.buf, cap.len, "abcd");
    rp_check(at_hide >= 0, "CB-01 hide present");
    rp_check(at_show > at_hide, "CB-01 show after hide");
    rp_check(at_text > at_hide, "CB-01 text after hide");
    rp_check(at_show > at_text, "CB-01 show after text");
    rp_check(scr.cursor_visible == 1, "CB-01 cursor visible at rest");
    expect_row(&scr, 0, "> abcd", "CB-01 content intact");

    repl89_priv_edit_free(&e);
}

static void test_repaint_single_emit(void)
{
    repl89_priv_edit e;
    repl89_priv_sink sink;
    repl89_priv_region oldr;
    repl89_priv_region newr;
    capture cap;

    repl89_priv_edit_init(&e);

    cap.len = 0;
    cap.emits = 0;
    sink.ctx = &cap;
    sink.emit = cap_emit;

    set_text(&e, "abc", 3);
    rp_check(repl89_priv_render_draw(&e, "> ", "", 8, 8, &sink, &oldr) ==
                 REPL89_OK,
             "SE-01 draw");

    cap.len = 0;
    cap.emits = 0;
    set_text(&e, "abcd", 4);
    rp_check(repl89_priv_render_content(&e, "> ", "", 8, 8, &sink, &oldr,
                                        &newr) == REPL89_OK,
             "SE-01 repaint");
    rp_check(cap.emits == 1, "SE-01 one emission");

    repl89_priv_edit_free(&e);
}

/* ---- Exhaustive geometry sweep ------------------------------------------- */

static const char *sweep_units[] = {
    "a",                        /* 1 cell */
    "\xE4\xB8\xAD",             /* CJK base, 2 cells */
    "e\xCC\x81",                /* combining sequence, 1 cell */
    "\xE2\x98\x81\xEF\xB8\x8F", /* text-default emoji + selector, 2 cells */
    "\t",                       /* tab stop */
    "\n"                        /* logical line break */
};

#define SWEEP_NUNITS 6

static unsigned int sweep_unit_cells(unsigned int i)
{
    static const unsigned int cells[] = {1, 2, 1, 2, 1, 0};

    return cells[i];
}

static size_t sweep_fill(char *buf, size_t cap, unsigned int want_cells)
{
    size_t len;
    unsigned int i;
    unsigned int got;
    size_t u;

    len = 0;
    i = 0;
    got = 0;
    while (got < want_cells)
    {
        u = strlen(sweep_units[i % SWEEP_NUNITS]);
        if (len + u >= cap)
        {
            break;
        }
        memcpy(buf + len, sweep_units[i % SWEEP_NUNITS], u);
        len = len + u;
        got = got + sweep_unit_cells(i % SWEEP_NUNITS);
        i = i + 1;
    }
    buf[len] = 0;
    return len;
}

static void sweep_prompt(char *buf, size_t cap, unsigned int cells, char ch)
{
    unsigned int i;

    if (cells >= cap)
    {
        cells = (unsigned int)(cap - 1);
    }
    for (i = 0; i < cells; ++i)
    {
        buf[i] = ch;
    }
    buf[cells] = 0;
}

static void sweep_clear(vt_screen *s, unsigned int cols)
{
    vt_init_cols(s, cols);
}

static void sweep_copy_screen(vt_screen *dst, const vt_screen *src)
{
    unsigned int r;
    unsigned int c;

    for (r = 0; r < VT_ROWS; ++r)
    {
        for (c = 0; c < src->cols; ++c)
        {
            dst->cells[r][c] = src->cells[r][c];
        }
    }
    dst->cols = src->cols;
    dst->row = src->row;
    dst->col = src->col;
    dst->wrap_pending = src->wrap_pending;
    dst->cursor_visible = src->cursor_visible;
}

static void sweep_compare(const repl89_priv_edit *e, const char *prompt,
                          const char *cont, unsigned int cols, unsigned int tab,
                          vt_screen *scr, const char *what)
{
    capture cap;
    repl89_priv_sink sink;
    repl89_priv_region reg;
    vt_screen want;
    char a[512];
    char b[512];
    char ctx[160];
    unsigned int r;
    unsigned int limit;

    cap.len = 0;
    sink.ctx = &cap;
    sink.emit = cap_emit;
    sweep_clear(&want, cols);
    rp_check(repl89_priv_render_draw(e, prompt, cont, cols, tab, &sink, &reg) ==
                 REPL89_OK,
             "sweep fresh draw");
    vt_feed(&want, cap.buf, cap.len);
    limit = reg.rows + 2;
    if (limit > VT_ROWS)
    {
        limit = VT_ROWS;
    }
    for (r = 0; r < limit; ++r)
    {
        vt_row_text(scr, r, a, sizeof a);
        vt_row_text(&want, r, b, sizeof b);
        sprintf(ctx, "%s r%u", what, r);
        rp_check_ctx(strcmp(a, b) == 0, "sweep row", ctx);
    }
    rp_check_ctx(scr->row == want.row && scr->col == want.col, "sweep cursor",
                 what);
    rp_check_ctx(scr->wrap_pending == want.wrap_pending, "sweep wrap", what);
    rp_check_ctx(scr->cursor_visible == want.cursor_visible, "sweep visible",
                 what);
}

static void sweep_case(unsigned int cols, unsigned int pw, unsigned int iw)
{
    char prompt[64];
    char cont[64];
    char input[256];
    size_t ilen;
    repl89_priv_edit base;
    repl89_priv_edit work;
    repl89_priv_sink sink;
    capture cap;
    repl89_priv_region oldr;
    repl89_priv_region newr;
    vt_screen base_scr;
    vt_screen scr;
    char ctx[160];
    size_t b;
    int d;
    unsigned int nc;

    sweep_prompt(prompt, sizeof prompt, pw, 'a');
    sweep_prompt(cont, sizeof cont, pw, 'b');
    ilen = sweep_fill(input, sizeof input, iw);

    repl89_priv_edit_init(&base);
    repl89_priv_edit_init(&work);
    set_text(&base, input, ilen);

    cap.len = 0;
    sink.ctx = &cap;
    sink.emit = cap_emit;

    vt_init(&base_scr);
    vt_set_cols(&base_scr, cols);
    rp_check(repl89_priv_render_draw(&base, prompt, cont, cols, 4, &sink,
                                     &oldr) == REPL89_OK,
             "sweep base draw");
    vt_feed(&base_scr, cap.buf, cap.len);

    /* Every grapheme boundary, every edit operation. */
    b = 0;
    while (b <= ilen)
    {
        size_t next;

        next = unicode89_grapheme_next((const unsigned char *)input, ilen, b);

        /* insert at the boundary */
        set_text(&work, input, b);
        rp_check(repl89_priv_edit_insert(&work, "a", 1) == REPL89_OK,
                 "sweep insert ok");
        sweep_copy_screen(&scr, &base_scr);
        cap.len = 0;
        rp_check(repl89_priv_render_content(&work, prompt, cont, cols, 4, &sink,
                                            &oldr, &newr) == REPL89_OK,
                 "sweep insert repaint");
        vt_feed(&scr, cap.buf, cap.len);
        sprintf(ctx, "SW c%u p%u i%u b%u ins", cols, pw, iw, (unsigned int)b);
        sweep_compare(&work, prompt, cont, cols, 4, &scr, ctx);

        /* delete-prev at the boundary */
        set_text(&work, input, b);
        rp_check(repl89_priv_edit_delete_prev(&work) == REPL89_OK,
                 "sweep delprev ok");
        sweep_copy_screen(&scr, &base_scr);
        cap.len = 0;
        rp_check(repl89_priv_render_content(&work, prompt, cont, cols, 4, &sink,
                                            &oldr, &newr) == REPL89_OK,
                 "sweep delprev repaint");
        vt_feed(&scr, cap.buf, cap.len);
        sprintf(ctx, "SW c%u p%u i%u b%u delp", cols, pw, iw, (unsigned int)b);
        sweep_compare(&work, prompt, cont, cols, 4, &scr, ctx);

        /* delete-next at the boundary */
        set_text(&work, input, b);
        rp_check(repl89_priv_edit_delete_next(&work) == REPL89_OK,
                 "sweep delnext ok");
        sweep_copy_screen(&scr, &base_scr);
        cap.len = 0;
        rp_check(repl89_priv_render_content(&work, prompt, cont, cols, 4, &sink,
                                            &oldr, &newr) == REPL89_OK,
                 "sweep delnext repaint");
        vt_feed(&scr, cap.buf, cap.len);
        sprintf(ctx, "SW c%u p%u i%u b%u deln", cols, pw, iw, (unsigned int)b);
        sweep_compare(&work, prompt, cont, cols, 4, &scr, ctx);

        /* kill to line start at the boundary */
        set_text(&work, input, b);
        repl89_priv_edit_kill_begin(&work);
        sweep_copy_screen(&scr, &base_scr);
        cap.len = 0;
        rp_check(repl89_priv_render_content(&work, prompt, cont, cols, 4, &sink,
                                            &oldr, &newr) == REPL89_OK,
                 "sweep killb repaint");
        vt_feed(&scr, cap.buf, cap.len);
        sprintf(ctx, "SW c%u p%u i%u b%u killb", cols, pw, iw, (unsigned int)b);
        sweep_compare(&work, prompt, cont, cols, 4, &scr, ctx);

        /* kill to line end at the boundary */
        set_text(&work, input, b);
        repl89_priv_edit_kill_end(&work);
        sweep_copy_screen(&scr, &base_scr);
        cap.len = 0;
        rp_check(repl89_priv_render_content(&work, prompt, cont, cols, 4, &sink,
                                            &oldr, &newr) == REPL89_OK,
                 "sweep kille repaint");
        vt_feed(&scr, cap.buf, cap.len);
        sprintf(ctx, "SW c%u p%u i%u b%u kille", cols, pw, iw, (unsigned int)b);
        sweep_compare(&work, prompt, cont, cols, 4, &scr, ctx);

        b = next;
        if (next == ilen)
        {
            break;
        }
    }

    /* Resize in both directions from the base geometry. */
    for (d = -2; d <= 2; ++d)
    {
        if (d == 0)
        {
            continue;
        }
        nc = (unsigned int)((int)cols + d);
        if (nc < 1)
        {
            continue;
        }
        if (nc > 12)
        {
            continue;
        }
        sweep_copy_screen(&scr, &base_scr);
        vt_resize(&scr, nc);
        cap.len = 0;
        rp_check(repl89_priv_render_resize(&base, prompt, cont, nc, 4, &sink,
                                           &oldr, &newr) == REPL89_OK,
                 "sweep resize repaint");
        vt_feed(&scr, cap.buf, cap.len);
        sprintf(ctx, "SW c%u p%u i%u r%u", cols, pw, iw, nc);
        sweep_compare(&base, prompt, cont, nc, 4, &scr, ctx);
    }

    repl89_priv_edit_free(&work);
    repl89_priv_edit_free(&base);
}

static void test_sweep(void)
{
    unsigned int cols;
    unsigned int pw;
    unsigned int iw;

    for (cols = 1; cols <= 12; ++cols)
    {
        for (pw = 0; pw <= cols + 2; ++pw)
        {
            for (iw = 0; iw <= 2 * cols + 2; ++iw)
            {
                sweep_case(cols, pw, iw);
            }
        }
    }
}

void test_render(void)
{
    repl89_priv_edit e;
    vt_screen scr;
    repl89_priv_region reg;

    repl89_priv_edit_init(&e);

    /* VT-01 single line, cursor at end */
    set_text(&e, "abc", 3);
    render(&e, "> ", "... ", 20, 8, &scr, &reg);
    expect_row(&scr, 0, "> abc", "VT-01");
    expect_cursor(&scr, 0, 5, "VT-01");
    rp_check(reg.rows == 1, "VT-01 rows");

    /* VT-02 cursor mid-line */
    set_text(&e, "abc", 1);
    render(&e, "> ", "... ", 20, 8, &scr, &reg);
    expect_row(&scr, 0, "> abc", "VT-02");
    expect_cursor(&scr, 0, 3, "VT-02");

    /* VT-03 empty submission shows the prompt */
    set_text(&e, "", 0);
    render(&e, "> ", "... ", 20, 8, &scr, &reg);
    expect_row(&scr, 0, "> ", "VT-03");
    expect_cursor(&scr, 0, 2, "VT-03");
    rp_check(reg.rows == 1, "VT-03 rows");

    /* VT-04 soft wrapping: the cursor at the right edge is physically on the
       last cell, since the logical column equals the width. */
    set_text(&e, "abcdefgh", 8);
    render(&e, "> ", "... ", 5, 8, &scr, &reg);
    expect_row(&scr, 0, "> abc", "VT-04 row0");
    expect_row(&scr, 1, "defgh", "VT-04 row1");
    expect_cursor(&scr, 1, 4, "VT-04");
    rp_check(reg.rows == 2, "VT-04 rows");

    /* VT-05 explicit newline uses the continuation prompt */
    set_text(&e, "a\nb", 3);
    render(&e, "> ", "... ", 20, 8, &scr, &reg);
    expect_row(&scr, 0, "> a", "VT-05 row0");
    expect_row(&scr, 1, "... b", "VT-05 row1");
    expect_cursor(&scr, 1, 5, "VT-05");

    /* VT-06 cursor returns to an earlier row */
    set_text(&e, "ab\ncd", 2);
    render(&e, "> ", ".. ", 20, 8, &scr, &reg);
    expect_row(&scr, 0, "> ab", "VT-06 row0");
    expect_row(&scr, 1, ".. cd", "VT-06 row1");
    expect_cursor(&scr, 0, 4, "VT-06");

    /* VT-07 multiline and wrapping together */
    set_text(&e, "abcd\nef", 7);
    render(&e, "> ", "", 4, 8, &scr, &reg);
    expect_row(&scr, 0, "> ab", "VT-07 row0");
    expect_row(&scr, 1, "cd", "VT-07 row1");
    expect_row(&scr, 2, "ef", "VT-07 row2");
    expect_cursor(&scr, 2, 2, "VT-07");
    rp_check(reg.rows == 3, "VT-07 rows");

    /* VT-08 CJK base occupies two cells */
    set_text(&e, "\xE4\xB8\xADx", 4);
    render(&e, ">", "", 20, 8, &scr, &reg);
    expect_row(&scr, 0, ">\xE4\xB8\xADx", "VT-08");
    expect_cursor(&scr, 0, 4, "VT-08");

    /* VT-09 combining sequence is one cell */
    set_text(&e, "e\xCC\x81", 3);
    render(&e, "", "", 20, 8, &scr, &reg);
    expect_row(&scr, 0, "e\xCC\x81", "VT-09");
    expect_cursor(&scr, 0, 1, "VT-09");

    /* VT-10 emoji presentation occupies two cells */
    set_text(&e, "\xF0\x9F\x98\x80", 4);
    render(&e, "", "", 20, 8, &scr, &reg);
    expect_row(&scr, 0, "\xF0\x9F\x98\x80", "VT-10");
    expect_cursor(&scr, 0, 2, "VT-10");

    /* VT-11 tab advances to the next tab stop */
    set_text(&e, "\tx", 2);
    render(&e, "", "", 20, 4, &scr, &reg);
    expect_row(&scr, 0, "    x", "VT-11");
    expect_cursor(&scr, 0, 5, "VT-11");

    /* VT-12 trailing LF leaves a continuation-prompt row */
    set_text(&e, "a\n", 2);
    render(&e, "> ", ". ", 20, 8, &scr, &reg);
    expect_row(&scr, 0, "> a", "VT-12 row0");
    expect_row(&scr, 1, ". ", "VT-12 row1");
    expect_cursor(&scr, 1, 2, "VT-12");
    rp_check(reg.rows == 2, "VT-12 rows");

    /* VT-13 cursor on a wrapped first row */
    set_text(&e, "abcdefgh", 2);
    render(&e, "> ", "", 5, 8, &scr, &reg);
    expect_row(&scr, 0, "> abc", "VT-13 row0");
    expect_row(&scr, 1, "defgh", "VT-13 row1");
    expect_cursor(&scr, 0, 4, "VT-13");

    /* VT-14 wide prompt */
    set_text(&e, "x", 1);
    render(&e, "\xE4\xB8\xAD", "", 20, 8, &scr, &reg);
    expect_row(&scr, 0, "\xE4\xB8\xADx", "VT-14");
    expect_cursor(&scr, 0, 3, "VT-14");

    test_vertical_layout();
    test_layout_edges();
    test_physical_edge();
    test_reflow();
    test_redraw();
    test_repaint();
    test_cursor_render();
    test_vt_autowrap_pending();
    test_vt_erase_while_wrap_pending();
    test_exact_width_repaint();
    test_prompt_overflow();
    test_continuation_prompt_overflow();
    test_stale_rows_all_cleared();
    test_cursor_hide_brackets();
    test_repaint_single_emit();
    test_sweep();

    repl89_priv_edit_free(&e);
}
