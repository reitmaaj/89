#ifndef REPL89_PRIV_H
#define REPL89_PRIV_H

#include <stddef.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <termios.h>

#include "../include/repl89.h"

#define REPL89_PRIV_INBUF 4096

/* DECTCEM cursor visibility sequences shared by the renderer, the session
   layer and tty leave. */
#define REPL89_PRIV_CURSOR_HIDE "\x1b[?25l"
#define REPL89_PRIV_CURSOR_SHOW "\x1b[?25h"

typedef struct repl89_priv_tty
{
    int in_fd;
    int out_fd;
    struct termios saved;
    int raw;
    unsigned int rows;
    unsigned int cols;
} repl89_priv_tty;

/* ---- Fault-injectable allocation ---------------------------------------- */

void *repl89_priv_mem_alloc(size_t n);
void *repl89_priv_mem_realloc(void *p, size_t n);
void repl89_priv_mem_free(void *p);

/* ---- Growable byte buffer ------------------------------------------------ */

typedef struct repl89_priv_buf
{
    char *data;
    size_t len;
    size_t cap;
} repl89_priv_buf;

void repl89_priv_buf_init(repl89_priv_buf *b);
void repl89_priv_buf_free(repl89_priv_buf *b);
void repl89_priv_buf_clear(repl89_priv_buf *b);
repl89_status repl89_priv_buf_reserve(repl89_priv_buf *b, size_t extra);
repl89_status repl89_priv_buf_insert(repl89_priv_buf *b, size_t pos,
                                     const char *p, size_t n);
repl89_status repl89_priv_buf_delete(repl89_priv_buf *b, size_t pos, size_t n);

/* Round a required capacity up to the next power-of-two growth step. */
size_t repl89_priv_cap_for(size_t need);

/* ---- Content policy ------------------------------------------------------ */

/* REPL89_OK when [p, p+n) is valid UTF-8 containing only LF/HT as controls;
   REPL89_EUTF8 for malformed input; REPL89_EINVAL for a forbidden control. */
repl89_status repl89_priv_content_check(const char *p, size_t n);

/* ---- Editor model -------------------------------------------------------- */

typedef struct repl89_priv_edit
{
    repl89_priv_buf buf;
    size_t cursor;
} repl89_priv_edit;

void repl89_priv_edit_init(repl89_priv_edit *e);
void repl89_priv_edit_free(repl89_priv_edit *e);
void repl89_priv_edit_reset(repl89_priv_edit *e);
repl89_status repl89_priv_edit_insert(repl89_priv_edit *e, const char *p,
                                      size_t n);
repl89_status repl89_priv_edit_delete_prev(repl89_priv_edit *e);
repl89_status repl89_priv_edit_delete_next(repl89_priv_edit *e);
void repl89_priv_edit_left(repl89_priv_edit *e);
void repl89_priv_edit_right(repl89_priv_edit *e);
void repl89_priv_edit_home(repl89_priv_edit *e);
void repl89_priv_edit_end(repl89_priv_edit *e);
void repl89_priv_edit_kill_begin(repl89_priv_edit *e);
void repl89_priv_edit_kill_end(repl89_priv_edit *e);

/* ---- Output sink --------------------------------------------------------- */

typedef struct repl89_priv_sink
{
    void *ctx;
    int (*emit)(void *ctx, const char *p, size_t n);
} repl89_priv_sink;

/* ---- Display updates ----------------------------------------------------- */

/* What a batch of input operations changed about the display. Values are
   ordered by dominance, so several operations collapse into the strongest. */
typedef enum repl89_priv_update
{
    REPL89_PRIV_UPDATE_NONE = 0,
    REPL89_PRIV_UPDATE_CURSOR,
    REPL89_PRIV_UPDATE_CONTENT,
    REPL89_PRIV_UPDATE_RESIZE
} repl89_priv_update;

/* ---- Renderer ------------------------------------------------------------ */

typedef struct repl89_priv_region
{
    unsigned int cols; /* terminal width used to construct the region */
    unsigned int rows;
    unsigned int cursor_row;
    unsigned int cursor_col; /* logical column, 0..cols inclusive */
    unsigned int end_row;
    unsigned int end_col; /* logical column, 0..cols inclusive */
} repl89_priv_region;

/* Width in terminal cells of the grapheme cluster [start, end) under the
   libunicode89 terminal cluster policy: wide/fullwidth bases, emoji
   presentation (including presentation selectors, joined sequences,
   regional indicators and keycaps) are two cells; combining-only clusters
   are zero; otherwise the base's scalar width. Returns 0 when the span is
   invalid (callers always pass valid clusters). */
int repl89_priv_cluster_width(const char *s, size_t start, size_t end);

/* Draw the submission starting at the current cursor position (the region's
   first row, column 0), using the primary prompt for the first logical line
   and cont (may be NULL) for later ones. Fills *out with the region's row
   count and the cursor's region-relative position. */
repl89_status repl89_priv_render_draw(const repl89_priv_edit *e,
                                      const char *prompt, const char *cont,
                                      unsigned int cols, unsigned int tab_width,
                                      const repl89_priv_sink *sink,
                                      repl89_priv_region *out);

/* Purely compute the rendered region for the given geometry without
   emitting anything. */
void repl89_priv_layout(const repl89_priv_edit *e, const char *prompt,
                        const char *cont, unsigned int cols,
                        unsigned int tab_width, repl89_priv_region *out);

/* Move the physical cursor from old's recorded cursor position to next's.
   The displayed text must not have changed; only cursor-motion escapes are
   emitted. */
repl89_status repl89_priv_render_cursor(const repl89_priv_sink *sink,
                                        const repl89_priv_region *old,
                                        const repl89_priv_region *next);

/* Repaint the submission over a previously drawn region: replacement rows
   are written before obsolete suffixes are erased, and whole stale rows are
   erased after the new content is complete. old->rows == 0 draws fresh. */
repl89_status repl89_priv_render_content(
    const repl89_priv_edit *e, const char *prompt, const char *cont,
    unsigned int cols, unsigned int tab_width, const repl89_priv_sink *sink,
    const repl89_priv_region *old, repl89_priv_region *out);

/* Result of reconstructing an old rendering under a new terminal width:
   the physical rows the old hard rows now occupy and where the old cursor
   now lies. Old hard rows never merge when growing. */
typedef struct repl89_priv_reflow
{
    unsigned int rows;
    unsigned int cursor_row;
    unsigned int cursor_col;
} repl89_priv_reflow;

void repl89_priv_layout_reflow(const repl89_priv_edit *e, const char *prompt,
                               const char *cont, unsigned int old_cols,
                               unsigned int new_cols, unsigned int tab_width,
                               repl89_priv_reflow *out);

/* Repaint after a terminal resize. The old region is reinterpreted through
   repl89_priv_layout_reflow, so no assumption is made that its recorded cursor
   position still describes the physical terminal. */
repl89_status repl89_priv_render_resize(
    const repl89_priv_edit *e, const char *prompt, const char *cont,
    unsigned int cols, unsigned int tab_width, const repl89_priv_sink *sink,
    const repl89_priv_region *old, repl89_priv_region *out);

/* Clear a previously drawn region. The terminal cursor must be at the
   region's recorded cursor position. Leaves the cursor at the region's
   first row, column 0. */
repl89_status repl89_priv_render_clear(const repl89_priv_sink *sink,
                                       const repl89_priv_region *reg);

/* Move from the region's recorded cursor position to the end of the last
   rendered row and emit CRLF, so application output begins on a new line. */
repl89_status repl89_priv_render_finalize(const repl89_priv_sink *sink,
                                          const repl89_priv_region *reg);

/* ---- Vertical movement --------------------------------------------------- */

#define REPL89_PRIV_WANT_CURSOR ((unsigned int)-1)

typedef struct repl89_priv_vmove
{
    unsigned int cur_row;
    unsigned int cur_col;
    unsigned int rows;
    size_t target; /* byte offset in the adjacent row (in_range only) */
    unsigned int target_col;
    int in_range; /* 0 when direction leaves the first/last row */
} repl89_priv_vmove;

/* Query the visual row above (direction < 0) or below (direction > 0) the
   cursor's row, choosing the grapheme boundary closest to want_col (or the
   cursor's own column for REPL89_PRIV_WANT_CURSOR). Pure layout; no rendering.
 */
void repl89_priv_layout_vertical(const repl89_priv_edit *e, const char *prompt,
                                 const char *cont, unsigned int cols,
                                 unsigned int tab_width, int direction,
                                 unsigned int want_col, repl89_priv_vmove *out);

/* ---- Bracketed paste ----------------------------------------------------- */

/* Sanitizing paste accumulator: CRLF and CR become LF, HT is preserved,
   every other Cc scalar is discarded, and malformed UTF-8 rejects the whole
   paste. The accumulated bytes are only inserted by the caller after
   repl89_priv_paste_finish() succeeds. */
typedef struct repl89_priv_paste
{
    repl89_priv_buf out;
    char partial[4];
    size_t partial_len;
    int pending_cr;
    repl89_status error;
} repl89_priv_paste;

void repl89_priv_paste_init(repl89_priv_paste *p);
void repl89_priv_paste_free(repl89_priv_paste *p);
void repl89_priv_paste_reset(repl89_priv_paste *p);
repl89_status repl89_priv_paste_feed(repl89_priv_paste *p, const char *s,
                                     size_t n);
repl89_status repl89_priv_paste_finish(repl89_priv_paste *p, repl89_text *text);

/* ---- Key decoder --------------------------------------------------------- */

typedef enum repl89_priv_key_type
{
    REPL89_PRIV_KEY_IGNORE = 0,
    REPL89_PRIV_KEY_TEXT,
    REPL89_PRIV_KEY_LEFT,
    REPL89_PRIV_KEY_RIGHT,
    REPL89_PRIV_KEY_UP,
    REPL89_PRIV_KEY_DOWN,
    REPL89_PRIV_KEY_HOME,
    REPL89_PRIV_KEY_END,
    REPL89_PRIV_KEY_DELETE,
    REPL89_PRIV_KEY_BACKSPACE,
    REPL89_PRIV_KEY_LF,
    REPL89_PRIV_KEY_SUBMIT,
    REPL89_PRIV_KEY_CANCEL,
    REPL89_PRIV_KEY_CTRL_D,
    REPL89_PRIV_KEY_CTRL_U,
    REPL89_PRIV_KEY_CTRL_K,
    REPL89_PRIV_KEY_CTRL_P,
    REPL89_PRIV_KEY_CTRL_N,
    REPL89_PRIV_KEY_PASTE_BEGIN,
    REPL89_PRIV_KEY_PASTE_END
} repl89_priv_key_type;

typedef struct repl89_priv_key
{
    repl89_priv_key_type type;
    size_t len; /* bytes of REPL89_PRIV_KEY_TEXT */
} repl89_priv_key;

/* Decode one key from [p, p+n). Returns bytes consumed, or 0 when the input
   is an incomplete escape sequence and more bytes are required. */
size_t repl89_priv_key_next(const char *p, size_t n, repl89_priv_key *key);

/* ---- History ------------------------------------------------------------- */

typedef struct repl89_priv_entry
{
    char *data;
    size_t len;
} repl89_priv_entry;

typedef struct repl89_priv_hist
{
    repl89_priv_entry *items;
    size_t count;
    size_t cap;
    size_t limit;
    size_t nav;
} repl89_priv_hist;

void repl89_priv_hist_init(repl89_priv_hist *h, size_t limit);
void repl89_priv_hist_free(repl89_priv_hist *h);
void repl89_priv_hist_clear(repl89_priv_hist *h);
repl89_status repl89_priv_hist_add(repl89_priv_hist *h, const char *p,
                                   size_t n);
const repl89_priv_entry *repl89_priv_hist_at(const repl89_priv_hist *h,
                                             size_t i);
void repl89_priv_hist_nav_reset(repl89_priv_hist *h);
const repl89_priv_entry *repl89_priv_hist_nav_prev(repl89_priv_hist *h);
const repl89_priv_entry *repl89_priv_hist_nav_next(repl89_priv_hist *h);

typedef enum repl89_state
{
    REPL89_INACTIVE = 0,
    REPL89_ACTIVE
} repl89_state;

struct repl89
{
    repl89_config config;
    const char *cont;
    const char *prompt;
    repl89_priv_edit edit;
    repl89_priv_hist hist;
    repl89_priv_paste paste;
    repl89_priv_buf draft;
    repl89_priv_tty tty;
    repl89_state state;
    int visible;
    int drawn;
    int in_paste;
    char inbuf[REPL89_PRIV_INBUF];
    size_t in_len;
    repl89_status error;
    repl89_priv_region region;
    unsigned int prefer_col;
    int prefer_active;
};

/* ---- Session helpers shared with the extended API ------------------------ */

repl89_status repl89_priv_session_clear(repl89 *r);
repl89_status repl89_priv_session_update(repl89 *r, repl89_priv_update update);
repl89_status repl89_priv_session_end(repl89 *r, int finalize);

#endif
