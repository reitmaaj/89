#include "private.h"
#include "re89.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#ifdef RE89_WITH_UNICODE89
#include "unicode89.h"
#endif

#define DEFAULT_NFA 8192
#define DEFAULT_DFA 1024
#define DEFAULT_DEPTH 128

struct fragment { size_t a, b; };
struct interval { unsigned long lo, hi; };
struct ranges { struct interval *v; size_t n, cap; };

enum expr_kind { EX_EMPTY, EX_EPSILON, EX_SET, EX_CONCAT, EX_UNION, EX_STAR };
struct expr {
    enum expr_kind kind;
    size_t a, b;
};
struct parser {
    re89_program *p;
    const unsigned char *s;
    size_t n, pos, depth;
    const char *error;
    struct expr *ast;
    size_t ast_n, ast_cap;
    struct ranges pool;
};
#define EX0 ((size_t)0)
#define EX1 ((size_t)1)

static int grow(void **out, size_t *cap, size_t need, size_t width)
{
    size_t c;
    void *v;
    if (need <= *cap) return 1;
    c = *cap ? *cap : 16;
    while (c < need) {
        if (c > NONE / 2) { c = need; break; }
        c *= 2;
    }
    if (c > NONE / width) return 0;
    v = realloc(*out, c * width);
    if (!v) return 0;
    *out = v;
    *cap = c;
    return 1;
}

static size_t node(struct parser *s)
{
    re89_program *p;
    void *v;
    size_t i;
    p = s->p;
    v = p->nodes;
    if (s->error) return NONE;
    if (p->n >= p->limit ||
        !grow(&v, &p->nc, p->n + 1, sizeof(*p->nodes))) {
        s->error = "NFA state limit or allocation failure";
        return NONE;
    }
    p->nodes = (struct node *)v;
    i = p->n++;
    p->nodes[i].head = p->nodes[i].id = NONE;
    p->nodes[i].productive = 0;
    return i;
}

static void edge(struct parser *s, size_t a, size_t b,
                 unsigned int lo, unsigned int hi)
{
    re89_program *p;
    void *v;
    p = s->p;
    v = p->edges;
    if (s->error) return;
    if (p->e == NONE ||
        !grow(&v, &p->ec, p->e + 1, sizeof(*p->edges))) {
        s->error = "edge allocation failure";
        return;
    }
    p->edges = (struct edge *)v;
    p->edges[p->e].dst = b;
    p->edges[p->e].lo = lo;
    p->edges[p->e].hi = hi;
    p->edges[p->e].next = p->nodes[a].head;
    p->nodes[a].head = p->e++;
}

static void eps(struct parser *s, size_t a, size_t b)
{
    edge(s, a, b, EPS, EPS);
}

static struct fragment fragment(struct parser *s)
{
    struct fragment f;
    f.a = node(s);
    f.b = node(s);
    return f;
}

static int peek(const struct parser *s)
{
    return s->pos < s->n ? s->s[s->pos] : -1;
}

static int take(struct parser *s, int c)
{
    if (peek(s) != c) return 0;
    ++s->pos;
    return 1;
}

static int scalar(unsigned long u)
{
#ifdef RE89_WITH_UNICODE89
    return u <= 0x10ffffUL && unicode89_is_scalar((unicode89_cp)u);
#else
    return u <= 0x10ffffUL && !(u >= 0xd800UL && u <= 0xdfffUL);
#endif
}

static int hex(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Strict UTF-8 pattern decoding. Escapes denote Unicode scalar values. */
static unsigned long symbol(struct parser *s)
{
    unsigned long u;
    int c, k, h;
#ifdef RE89_WITH_UNICODE89
    unicode89_cp cp;
    size_t next;
#else
    unsigned long min;
#endif
    c = peek(s);
    if (c < 0) goto invalid;
    ++s->pos;
    if (c == '\\') {
        c = peek(s);
        if (c < 0) goto invalid;
        ++s->pos;
        if (c == 'n') return 10;
        if (c == 'r') return 13;
        if (c == 't') return 9;
        if (c == '0') return 0;
        if (c == 'x' || c == 'u' || c == 'U') {
            k = c == 'x' ? 2 : c == 'u' ? 4 : 8;
            u = 0;
            while (k--) {
                h = hex(peek(s));
                if (h < 0 || u > 0x10ffffUL / 16) goto invalid;
                ++s->pos;
                u = 16 * u + (unsigned long)h;
            }
            if (!scalar(u)) goto invalid;
            return u;
        }
        if (c && c < 128 && strchr("\\()[]|*+?.^-{}$/", c))
            return (unsigned long)c;
        goto invalid;
    }
    if (c < 128) return (unsigned long)c;
#ifdef RE89_WITH_UNICODE89
    if (unicode89_utf8_decode(s->s, s->n, s->pos - 1, &cp, &next)
        != UNICODE89_OK) goto invalid;
    s->pos = next;
    return (unsigned long)cp;
#else
    if (c >= 0xc2 && c <= 0xdf) {
        u = (unsigned long)(c & 31); k = 1; min = 0x80;
    } else if (c >= 0xe0 && c <= 0xef) {
        u = (unsigned long)(c & 15); k = 2; min = 0x800;
    } else if (c >= 0xf0 && c <= 0xf4) {
        u = (unsigned long)(c & 7); k = 3; min = 0x10000;
    } else goto invalid;
    while (k--) {
        c = peek(s);
        if (c < 0x80 || c > 0xbf) goto invalid;
        ++s->pos;
        u = (u << 6) | (unsigned long)(c & 63);
    }
    if (u < min || !scalar(u)) goto invalid;
    return u;
#endif
invalid:
    s->error = "invalid scalar or escape";
    return 0;
}

static int encode(unsigned long u, unsigned char *b)
{
#ifdef RE89_WITH_UNICODE89
    return unicode89_utf8_encode((unicode89_cp)u, b);
#else
    if (u < 0x80) { b[0] = (unsigned char)u; return 1; }
    if (u < 0x800) {
        b[0] = (unsigned char)(0xc0 | (u >> 6));
        b[1] = (unsigned char)(0x80 | (u & 63)); return 2;
    }
    if (u < 0x10000) {
        b[0] = (unsigned char)(0xe0 | (u >> 12));
        b[1] = (unsigned char)(0x80 | ((u >> 6) & 63));
        b[2] = (unsigned char)(0x80 | (u & 63)); return 3;
    }
    b[0] = (unsigned char)(0xf0 | (u >> 18));
    b[1] = (unsigned char)(0x80 | ((u >> 12) & 63));
    b[2] = (unsigned char)(0x80 | ((u >> 6) & 63));
    b[3] = (unsigned char)(0x80 | (u & 63)); return 4;
#endif
}

/* Decompose an equal-length UTF-8 lexicographic interval into boxes.
 * Interior suffix digits range from 0x80 to 0xbf. */
static void box_range(struct parser *s, size_t a, size_t b,
                      const unsigned char *lo, const unsigned char *hi,
                      int n)
{
    unsigned char low[4], high[4];
    size_t t;
    int i, full;
    if (s->error) return;
    if (n == 1) { edge(s, a, b, lo[0], hi[0]); return; }
    full = 1;
    for (i = 1; i < n; ++i)
        if (lo[i] != 0x80 || hi[i] != 0xbf) full = 0;
    if (lo[0] == hi[0] || full) {
        t = node(s);
        edge(s, a, t, lo[0], hi[0]);
        box_range(s, t, b, lo + 1, hi + 1, n - 1);
        return;
    }
    for (i = 0; i < n - 1; ++i) { low[i] = 0x80; high[i] = 0xbf; }
    t = node(s);
    edge(s, a, t, lo[0], lo[0]);
    box_range(s, t, b, lo + 1, high, n - 1);
    if ((int)lo[0] + 1 < hi[0]) {
        t = node(s);
        edge(s, a, t, lo[0] + 1U, hi[0] - 1U);
        box_range(s, t, b, low, high, n - 1);
    }
    t = node(s);
    edge(s, a, t, hi[0], hi[0]);
    box_range(s, t, b, low, hi + 1, n - 1);
}

static void unicode_range(struct parser *s, struct fragment f,
                          unsigned long lo, unsigned long hi)
{
    static const unsigned long starts[] = {0, 0x80, 0x800, 0xe000, 0x10000};
    static const unsigned long ends[] = {0x7f, 0x7ff, 0xd7ff, 0xffff, 0x10ffff};
    unsigned char a[4] = {0, 0, 0, 0}, b[4] = {0, 0, 0, 0};
    unsigned long l, h;
    int i, n;
    for (i = 0; i < 5; ++i) {
        l = lo > starts[i] ? lo : starts[i];
        h = hi < ends[i] ? hi : ends[i];
        if (l > h) continue;
        n = encode(l, a);
        if (n <= 0 || n > 4 || encode(h, b) != n) {
            s->error = "invalid UTF-8 scalar range";
            return;
        }
        box_range(s, f.a, f.b, a, b, n);
    }
}

static int interval_cmp(const void *x, const void *y)
{
    const struct interval *a, *b;
    a = (const struct interval *)x;
    b = (const struct interval *)y;
    return a->lo < b->lo ? -1 : a->lo > b->lo ? 1 : 0;
}

static void add_range(struct parser *s, struct ranges *r,
                      unsigned long lo, unsigned long hi)
{
    void *v;
    v = r->v;
    if (s->error) return;
    if (lo > hi) { s->error = "reversed character range"; return; }
    if (r->n >= s->p->limit ||
        !grow(&v, &r->cap, r->n + 1, sizeof(*r->v))) {
        s->error = "character class limit or allocation failure";
        return;
    }
    r->v = (struct interval *)v;
    r->v[r->n].lo = lo;
    r->v[r->n++].hi = hi;
}

/* AST nodes are immutable and refer to earlier nodes by index. EX0 and
 * EX1 denote the canonical empty language and epsilon respectively.
 * For EX_SET, a,b index a slice of the normalized interval pool. */
static size_t ast_new(struct parser *s, enum expr_kind kind, size_t a, size_t b)
{
    size_t i;
    void *v;
    if (s->error) return EX0;
    v = s->ast;
    if (s->ast_n >= s->p->limit ||
        !grow(&v, &s->ast_cap, s->ast_n + 1, sizeof(*s->ast))) {
        s->error = "expression limit or allocation failure";
        return EX0;
    }
    s->ast = (struct expr *)v;
    i = s->ast_n++;
    s->ast[i].kind = kind; s->ast[i].a = a; s->ast[i].b = b;
    return i;
}

static size_t combine(struct parser *s, enum expr_kind kind, size_t a, size_t b)
{
    if (s->error) return EX0;
    switch (kind) {
    case EX_CONCAT:
        if (a == EX0 || b == EX0) return EX0;
        if (a == EX1) return b;
        if (b == EX1) return a;
        if (a == b && s->ast[a].kind == EX_STAR) return a;
        break;
    case EX_UNION:
        if (a == EX0 || a == b) return b;
        if (b == EX0) return a;
        break;
    case EX_STAR:
        if (a == EX0 || a == EX1) return EX1;
        if (s->ast[a].kind == EX_STAR) return a;
        break;
    default:
        s->error = "invalid expression constructor"; return EX0;
    }
    return ast_new(s, kind, a, b);
}

static size_t set_range(struct parser *s, unsigned long lo, unsigned long hi)
{
    size_t start;
    start = s->pool.n;
    add_range(s, &s->pool, lo, hi);
    return ast_new(s, EX_SET, start, 1);
}

static size_t character_class(struct parser *s)
{
    struct ranges r;
    unsigned long lo, hi, cursor;
    size_t i, k, start;
    int neg;
    memset(&r, 0, sizeof(r));
    neg = take(s, '^');
    while (!s->error && peek(s) != ']' && peek(s) >= 0) {
        lo = symbol(s);
        hi = lo;
        if (peek(s) == '-' && s->pos + 1 < s->n &&
            s->s[s->pos + 1] != ']') {
            ++s->pos;
            hi = symbol(s);
        }
        add_range(s, &r, lo, hi);
    }
    if (!take(s, ']') && !s->error) s->error = "unclosed character class";
    if (!s->error && r.n) qsort(r.v, r.n, sizeof(*r.v), interval_cmp);
    k = 0;
    for (i = 0; !s->error && i < r.n; ++i) {
        if (k && r.v[i].lo <= r.v[k - 1].hi + 1) {
            if (r.v[i].hi > r.v[k - 1].hi) r.v[k - 1].hi = r.v[i].hi;
        } else r.v[k++] = r.v[i];
    }
    start = s->pool.n;
    cursor = 0;
    for (i = 0; !s->error && i < k; ++i) {
        if (neg) {
            if (cursor < r.v[i].lo)
                add_range(s, &s->pool, cursor, r.v[i].lo - 1);
            cursor = r.v[i].hi + 1;
        } else add_range(s, &s->pool, r.v[i].lo, r.v[i].hi);
    }
    if (neg && cursor <= 0x10ffffUL)
        add_range(s, &s->pool, cursor, 0x10ffffUL);
    free(r.v);
    if (s->pool.n == start) return EX0;
    return ast_new(s, EX_SET, start, s->pool.n - start);
}

static size_t expression(struct parser *);

static size_t atom(struct parser *s)
{
    size_t f;
    unsigned long u;
    int c;
    if (take(s, '(')) {
        if (++s->depth > s->p->depth) {
            s->error = "group nesting limit"; return EX0;
        }
        f = expression(s);
        --s->depth;
        if (!take(s, ')') && !s->error) s->error = "unclosed group";
        return f;
    }
    if (take(s, '[')) return character_class(s);
    if (take(s, '.')) return set_range(s, 0, 0x10ffffUL);
    c = peek(s);
    if (c < 0 || (c && strchr(")*+?|]{}^$", c))) {
        s->error = "unexpected metacharacter"; return EX0;
    }
    u = symbol(s);
    return set_range(s, u, u);
}

struct repetition { size_t min, max; int unbounded; };

/* Return whether at least one decimal digit was present. Check before
 * multiplying so even arbitrarily long bounds cannot wrap. */
static int decimal(struct parser *s, size_t *value)
{
    int c, present;
    size_t digit;
    *value = 0;
    present = 0;
    while ((c = peek(s)) >= '0' && c <= '9') {
        present = 1;
        digit = (size_t)(c - '0');
        if (*value > (NONE - digit) / 10) {
            s->error = "repetition bound overflow";
            return 0;
        }
        *value = *value * 10 + digit;
        ++s->pos;
    }
    return present;
}

/* The opening brace has already been consumed. No omitted exact bound
 * or doubly omitted interval is valid. */
static int repetition_bounds(struct parser *s, struct repetition *r)
{
    int has_min, has_max;
    has_min = decimal(s, &r->min);
    if (s->error) return 0;
    r->max = r->min;
    r->unbounded = 0;
    if (take(s, ',')) {
        has_max = decimal(s, &r->max);
        if (s->error) return 0;
        if (!has_min && !has_max) goto invalid;
        r->unbounded = !has_max;
    } else if (!has_min) goto invalid;
    if (!take(s, '}')) goto invalid;
    if (!r->unbounded && r->min > r->max) {
        s->error = "reversed repetition bounds";
        return 0;
    }
    return 1;
invalid:
    s->error = "invalid repetition bounds";
    return 0;
}

/* Build R^n by repeated squaring in the existing immutable AST DAG.
 * This uses logarithmically many constructors, not n parser iterations.
 * Lowering expands independent copies and enforces the NFA state budget. */
static size_t power(struct parser *s, size_t f, size_t n)
{
    size_t result;
    result = EX1;
    while (n && !s->error) {
        if (n % 2) result = combine(s, EX_CONCAT, result, f);
        n /= 2;
        if (n) f = combine(s, EX_CONCAT, f, f);
    }
    return result;
}

static size_t counted_repeat(struct parser *s, size_t f)
{
    struct repetition r;
    size_t head, tail;
    if (!repetition_bounds(s, &r)) return EX0;
    head = power(s, f, r.min);
    if (r.unbounded) tail = combine(s, EX_STAR, f, EX0);
    else if (r.min == r.max) return head;
    else {
        tail = combine(s, EX_UNION, EX1, f);
        tail = power(s, tail, r.max - r.min);
    }
    return combine(s, EX_CONCAT, head, tail);
}

static size_t repeat(struct parser *s)
{
    size_t f, g;
    int c;
    f = atom(s);
    if (!s->error && take(s, '{')) return counted_repeat(s, f);
    c = peek(s);
    if (!s->error && (c == '*' || c == '+' || c == '?')) {
        ++s->pos;
        if (c == '?') return combine(s, EX_UNION, EX1, f);
        g = combine(s, EX_STAR, f, EX0);
        if (c == '+') return combine(s, EX_CONCAT, f, g);
        return g;
    }
    return f;
}

static size_t sequence(struct parser *s)
{
    size_t f, g;
    int c;
    f = EX1;
    while (!s->error) {
        c = peek(s);
        if (c < 0 || c == '|' || c == ')') break;
        g = repeat(s);
        f = combine(s, EX_CONCAT, f, g);
    }
    return f;
}

static size_t expression(struct parser *s)
{
    size_t f, g;
    f = sequence(s);
    while (!s->error && take(s, '|')) {
        g = sequence(s);
        f = combine(s, EX_UNION, f, g);
    }
    return f;
}

struct lower_task { size_t id, a, b; };

static void push_task(struct lower_task *tasks, size_t *n,
                      size_t id, size_t a, size_t b)
{
    tasks[*n].id = id; tasks[*n].a = a; tasks[*n].b = b;
    ++*n;
}

/* Explicit work stack, bounded by the AST depth (at most ast_n).
 * Each expanded AST edge gets its own endpoints. Special-case R R*
 * to avoid repeated expansion of the shared child in positive closure. */
static struct fragment lower(struct parser *s, size_t root)
{
    struct fragment f, g;
    struct lower_task *tasks, t;
    struct expr e, right;
    size_t n, i, mid;
    f = fragment(s);
    if (s->error) return f;
    tasks = (struct lower_task *)re89_priv_array(s->ast_n, sizeof(*tasks));
    if (!tasks) { s->error = "lowering allocation failure"; return f; }
    n = 0;
    push_task(tasks, &n, root, f.a, f.b);
    while (n && !s->error) {
        t = tasks[--n]; e = s->ast[t.id];
        switch (e.kind) {
        case EX_EMPTY: break;
        case EX_EPSILON: eps(s, t.a, t.b); break;
        case EX_SET:
            if (e.b && (!s->pool.v || e.a > s->pool.n ||
                        e.b > s->pool.n - e.a)) {
                s->error = "invalid character range pool";
                break;
            }
            g.a = t.a; g.b = t.b;
            for (i = 0; i < e.b && !s->error; ++i)
                unicode_range(s, g, s->pool.v[e.a + i].lo,
                               s->pool.v[e.a + i].hi);
            break;
        case EX_CONCAT:
            right = s->ast[e.b];
            if (right.kind == EX_STAR && right.a == e.a) {
                g = fragment(s);
                eps(s, t.a, g.a); eps(s, g.b, t.b);
                eps(s, g.b, g.a);
                push_task(tasks, &n, e.a, g.a, g.b);
            } else {
                mid = node(s);
                push_task(tasks, &n, e.b, mid, t.b);
                push_task(tasks, &n, e.a, t.a, mid);
            }
            break;
        case EX_UNION:
            push_task(tasks, &n, e.b, t.a, t.b);
            push_task(tasks, &n, e.a, t.a, t.b);
            break;
        case EX_STAR:
            g = fragment(s);
            eps(s, t.a, t.b); eps(s, t.a, g.a);
            eps(s, g.b, t.b); eps(s, g.b, g.a);
            push_task(tasks, &n, e.a, g.a, g.b);
            break;
        }
    }
    free(tasks);
    return f;
}

static void ast_clear(struct parser *s)
{
    free(s->ast); s->ast = NULL; s->ast_n = s->ast_cap = 0;
    free(s->pool.v); memset(&s->pool, 0, sizeof(s->pool));
}

/* Remove configurations from which no accepting node is reachable. */
static void productivity(re89_program *p)
{
    size_t i, e;
    int changed;
    for (i = 0; i < p->n; ++i)
        p->nodes[i].productive = p->nodes[i].id != NONE;
    do {
        changed = 0;
        for (i = p->n; i > 0; --i) {
            if (p->nodes[i - 1].productive) continue;
            for (e = p->nodes[i - 1].head; e != NONE; e = p->edges[e].next) {
                if (p->nodes[p->edges[e].dst].productive) {
                    p->nodes[i - 1].productive = 1;
                    changed = 1;
                    break;
                }
            }
        }
    } while (changed);
}

static void alphabet(re89_program *p)
{
    unsigned char cuts[256];
    size_t i;
    unsigned int b;
    memset(cuts, 0, sizeof(cuts));
    cuts[0] = 1;
    for (i = 0; i < p->e; ++i) {
        if (p->edges[i].lo == EPS) continue;
        cuts[p->edges[i].lo] = 1;
        if (p->edges[i].hi < 255) cuts[p->edges[i].hi + 1] = 1;
    }
    p->classes = 0;
    for (b = 0; b < 256; ++b) {
        if (cuts[b]) p->rep[p->classes++] = b;
        p->cls[b] = p->classes - 1;
    }
}

re89_program *re89_compile(const re89_pattern *patterns, size_t count,
                           const re89_limits *lim, re89_error *err)
{
    re89_program *p;
    struct parser s;
    struct fragment f;
    size_t i, root;
    if (err) { err->pattern = err->offset = 0; err->message = NULL; }
    if (!patterns || !count || CHAR_BIT != 8) {
        if (err) err->message = "nonempty pattern set and 8-bit bytes required";
        return NULL;
    }
    p = (re89_program *)calloc(1, sizeof(*p));
    if (!p) { if (err) err->message = "allocation failure"; return NULL; }
    p->limit = lim && lim->max_nfa_states ? lim->max_nfa_states : DEFAULT_NFA;
    p->dlimit = lim && lim->max_dfa_states ? lim->max_dfa_states : DEFAULT_DFA;
    p->depth = lim && lim->max_depth ? lim->max_depth : DEFAULT_DEPTH;
    p->count = count;
    memset(&s, 0, sizeof(s));
    s.p = p;
    p->start = node(&s);
    f.a = f.b = NONE;
    for (i = 0; i < count && !s.error; ++i) {
        s.s = (const unsigned char *)patterns[i].data;
        s.n = patterns[i].length;
        s.pos = s.depth = 0;
        if (!s.s && s.n) { s.error = "NULL pattern"; break; }
        (void)ast_new(&s, EX_EMPTY, 0, 0);
        (void)ast_new(&s, EX_EPSILON, 0, 0);
        root = expression(&s);
        if (!s.error && s.pos != s.n) s.error = "unexpected closing delimiter";
        if (!s.error) {
            f = lower(&s, root);
            eps(&s, p->start, f.a);
        }
        ast_clear(&s);
        if (s.error) break;
        p->nodes[f.b].id = i;
    }
    if (s.error) {
        if (err) { err->pattern = i < count ? i : count - 1;
                   err->offset = s.pos; err->message = s.error; }
        re89_program_free(p);
        return NULL;
    }
    productivity(p);
    alphabet(p);
    return p;
}

void re89_program_free(re89_program *p)
{
    if (!p) return;
    free(p->nodes); free(p->edges); free(p);
}

size_t re89_pattern_count(const re89_program *p) { return p->count; }

