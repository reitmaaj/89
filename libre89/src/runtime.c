#include "private.h"
#include "re89.h"
#include "re89_dfa.h"
#include <stdlib.h>
#include <string.h>

void *re89_priv_array(size_t n, size_t width)
{
    if (width && n > NONE / width) return NULL;
    return calloc(n ? n : 1, width);
}

/* Queue contains each state at most once. */
static void closure(re89_context *c, unsigned char *set)
{
    const re89_program *p;
    size_t i, h, t, e, dst;
    p = c->p;
    t = 0;
    for (i = 0; i < p->n; ++i) if (set[i]) c->queue[t++] = i;
    for (h = 0; h < t; ++h) {
        for (e = p->nodes[c->queue[h]].head; e != NONE; e = p->edges[e].next) {
            dst = p->edges[e].dst;
            if (p->edges[e].lo == EPS && !set[dst] && p->nodes[dst].productive) {
                set[dst] = 1;
                c->queue[t++] = dst;
            }
        }
    }
}

static void move(re89_context *c, const unsigned char *from,
                 unsigned char *to, unsigned int byte)
{
    const re89_program *p;
    size_t i, e;
    p = c->p;
    memset(to, 0, p->n);
    for (i = 0; i < p->n; ++i) {
        if (!from[i]) continue;
        for (e = p->nodes[i].head; e != NONE; e = p->edges[e].next) {
            if (p->edges[e].lo <= byte && byte <= p->edges[e].hi &&
                p->nodes[p->edges[e].dst].productive)
                to[p->edges[e].dst] = 1;
        }
    }
    closure(c, to);
}

static int label(const re89_program *p, const unsigned char *set,
                 unsigned char *out)
{
    size_t i;
    int live;
    live = 0;
    memset(out, 0, p->count);
    for (i = 0; i < p->n; ++i) {
        if (!set[i]) continue;
        live = 1;
        if (p->nodes[i].id != NONE) out[p->nodes[i].id] = 1;
    }
    return live;
}

/* Open addressing with a maximum load of one half. Index entries
 * encode state ID plus one; zero denotes an unused slot. */
static size_t subset_hash(const unsigned char *set, size_t n)
{
    size_t i, h;
    h = 5381;
    for (i = 0; i < n; ++i) h = h * 33U ^ (size_t)set[i];
    return h;
}

static void clear_cache(re89_context *c)
{
    c->used = 0;
    memset(c->index, 0, c->slots * sizeof(*c->index));
}

static size_t intern(re89_context *c, const unsigned char *set)
{
    size_t i, k, slot;
    const re89_program *p;
    p = c->p;
    if (!c->cap || !c->slots || c->fallback) return NONE;
    slot = subset_hash(set, p->n) % c->slots;
    while (c->index[slot]) {
        i = c->index[slot] - 1;
        if (!memcmp(c->sets + i * p->n, set, p->n)) return i;
        if (++slot == c->slots) slot = 0;
    }
    if (c->used == c->cap) return NONE;
    i = c->used++;
    c->index[slot] = i + 1;
    memcpy(c->sets + i * p->n, set, p->n);
    c->live[i] = (unsigned char)label(p, set, c->labels + i * p->count);
    for (k = 0; k < p->classes; ++k) c->trans[i * p->classes + k] = NONE;
    return i;
}

static const unsigned char *active(const re89_context *c)
{
    return c->current == NONE ? c->scratch : c->sets + c->current * c->p->n;
}

static void reset_subset(re89_context *c)
{
    c->rebuilds = 0;
    c->fallback = 0;
    memset(c->scratch, 0, c->p->n);
    if (c->p->nodes[c->p->start].productive) c->scratch[c->p->start] = 1;
    closure(c, c->scratch);
    c->current = intern(c, c->scratch);
}

void re89_reset(re89_context *c)
{
    if (c->strategy == RE89_DFA) { c->current = 0; return; }
    reset_subset(c);
}

static int eager(re89_context *c)
{
    size_t i, j, dst;
    const re89_program *p;
    p = c->p;
    for (i = 0; i < c->used; ++i) {
        for (j = 0; j < p->classes; ++j) {
            move(c, c->sets + i * p->n, c->temp, p->rep[j]);
            dst = intern(c, c->temp);
            if (dst == NONE) return 0;
            c->trans[i * p->classes + j] = dst;
        }
    }
    return 1;
}

/* Moore refinement for a total labelled DFA. Representatives appear in
 * first-state order, so the initial state retains ID zero. */
static int same_signature(const re89_context *c, size_t a, size_t b,
                          const size_t *group)
{
    size_t k;
    const re89_program *p;
    p = c->p;
    if (group[a] != group[b]) return 0;
    for (k = 0; k < p->classes; ++k)
        if (group[c->trans[a * p->classes + k]] !=
            group[c->trans[b * p->classes + k]]) return 0;
    return 1;
}

static int minimize(re89_context *c)
{
    size_t *g, *next, *rep, *swap;
    size_t i, j, k, groups, old, n;
    const re89_program *p;
    p = c->p;
    n = c->used;
    g = (size_t *)re89_priv_array(n, sizeof(*g));
    next = (size_t *)re89_priv_array(n, sizeof(*next));
    rep = (size_t *)re89_priv_array(n, sizeof(*rep));
    if (!g || !next || !rep) { free(g); free(next); free(rep); return 0; }
    groups = 0;
    for (i = 0; i < n; ++i) {
        for (j = 0; j < groups; ++j)
            if (!memcmp(c->labels + i * p->count,
                        c->labels + rep[j] * p->count, p->count)) break;
        if (j == groups) rep[groups++] = i;
        g[i] = j;
    }
    do {
        old = groups;
        groups = 0;
        for (i = 0; i < n; ++i) {
            for (j = 0; j < groups; ++j)
                if (same_signature(c, i, rep[j], g)) break;
            if (j == groups) rep[groups++] = i;
            next[i] = j;
        }
        swap = g; g = next; next = swap;
    } while (old != groups);
    for (i = 0; i < groups; ++i) {
        j = rep[i];
        memmove(c->labels + i * p->count,
                c->labels + j * p->count, p->count);
        c->live[i] = c->live[j];
        for (k = 0; k < p->classes; ++k)
            c->trans[i * p->classes + k] =
                g[c->trans[j * p->classes + k]];
    }
    c->used = groups;
    free(g); free(next); free(rep);
    return 1;
}

re89_context *re89_context_new(const re89_program *p, re89_strategy strategy,
                               size_t budget)
{
    re89_context *c;
    if (!p || (strategy != RE89_NFA && strategy != RE89_ADAPTIVE &&
               strategy != RE89_DFA)) return NULL;
    if (!budget) budget = p->dlimit;
    if (budget > p->dlimit) budget = p->dlimit;
    if (strategy == RE89_NFA) budget = 0;
    if (!p->n || !p->classes || !p->count ||
        budget > NONE / p->n || budget > NONE / p->classes ||
        budget > NONE / p->count || budget > (NONE - 1) / 2) return NULL;
    c = (re89_context *)calloc(1, sizeof(*c));
    if (!c) return NULL;
    c->p = p; c->strategy = strategy; c->cap = budget;
    c->slots = budget * 2 + 1;
    c->index = (size_t *)re89_priv_array(c->slots, sizeof(*c->index));
    c->sets = (unsigned char *)re89_priv_array(budget * p->n, 1);
    c->scratch = (unsigned char *)re89_priv_array(p->n, 1);
    c->temp = (unsigned char *)re89_priv_array(p->n, 1);
    c->labels = (unsigned char *)re89_priv_array(budget * p->count, 1);
    c->live = (unsigned char *)re89_priv_array(budget, 1);
    c->trans = (size_t *)re89_priv_array(budget * p->classes, sizeof(size_t));
    c->queue = (size_t *)re89_priv_array(p->n, sizeof(size_t));
    if (!c->sets || !c->scratch || !c->temp || !c->labels || !c->live ||
        !c->trans || !c->queue || !c->index) { re89_context_free(c); return NULL; }
    reset_subset(c);
    if (strategy == RE89_DFA) {
        if (!c->used || !eager(c) || !minimize(c)) { re89_context_free(c); return NULL; }
        /* A total minimized DFA needs only transitions and labels. */
        free(c->sets); c->sets = NULL;
        free(c->index); c->index = NULL;
        free(c->scratch); c->scratch = NULL;
        free(c->temp); c->temp = NULL;
        free(c->queue); c->queue = NULL;
    }
    return c;
}

void re89_context_free(re89_context *c)
{
    if (!c) return;
    free(c->sets); free(c->scratch); free(c->temp); free(c->labels);
    free(c->live); free(c->trans); free(c->queue); free(c->index); free(c);
}

void re89_step(re89_context *c, unsigned char byte)
{
    size_t k, dst, old;
    unsigned char *swap;
    old = c->current;
    k = c->p->cls[byte];
    if (c->strategy == RE89_DFA) {
        c->current = c->trans[old * c->p->classes + k];
        return;
    }
    if (old != NONE) {
        dst = c->trans[old * c->p->classes + k];
        if (dst != NONE) { c->current = dst; return; }
    }
    move(c, active(c), c->temp, byte);
    dst = intern(c, c->temp);
    if (dst == NONE && c->strategy == RE89_ADAPTIVE && !c->fallback) {
        /* temp owns the complete successor subset, independent of cache.
         * Never retain indices across a reset. After two resets during
         * a recognition, switch to NFA simulation to bound cache churn. */
        if (c->rebuilds < 2) {
            ++c->rebuilds;
            clear_cache(c);
            old = NONE;
            dst = intern(c, c->temp);
        } else {
            c->fallback = 1;
        }
    }
    if (old != NONE) c->trans[old * c->p->classes + k] = dst;
    c->current = dst;
    if (dst == NONE) {
        swap = c->scratch; c->scratch = c->temp; c->temp = swap;
    }
}

int re89_dead(const re89_context *c)
{
    size_t i;
    if (c->strategy == RE89_DFA || c->current != NONE)
        return !c->live[c->current];
    for (i = 0; i < c->p->n; ++i) if (c->scratch[i]) return 0;
    return 1;
}

void re89_accept(const re89_context *c, unsigned char *out)
{
    if (c->strategy == RE89_DFA || c->current != NONE)
        memcpy(out, c->labels + c->current * c->p->count, c->p->count);
    else (void)label(c->p, c->scratch, out);
}

void re89_match(re89_context *c, const unsigned char *s, size_t n,
                unsigned char *out)
{
    size_t i;
    re89_reset(c);
    for (i = 0; i < n && !re89_dead(c); ++i) re89_step(c, s[i]);
    re89_accept(c, out);
}

/* Avoid an additional result buffer: inspect current acceptance then copy. */
static int accepting(const re89_context *c)
{
    size_t i;
    const unsigned char *v;
    if (c->strategy == RE89_DFA || c->current != NONE) {
        v = c->labels + c->current * c->p->count;
        for (i = 0; i < c->p->count; ++i) if (v[i]) return 1;
    } else {
        for (i = 0; i < c->p->n; ++i)
            if (c->scratch[i] && c->p->nodes[i].id != NONE) return 1;
    }
    return 0;
}

int re89_prefix(re89_context *c, const unsigned char *s, size_t n,
                size_t *consumed, unsigned char *out)
{
    size_t i;
    int found;
    re89_reset(c);
    *consumed = 0;
    memset(out, 0, c->p->count);
    found = accepting(c);
    if (found) re89_accept(c, out);
    for (i = 0; i < n && !re89_dead(c); ++i) {
        re89_step(c, s[i]);
        if (accepting(c)) {
            found = 1;
            *consumed = i + 1;
            re89_accept(c, out);
        }
    }
    return found;
}


int re89_priv_state_accepts(const re89_context *c, size_t i)
{
    size_t j;
    for (j = 0; j < c->p->count; ++j)
        if (c->labels[i * c->p->count + j]) return 1;
    return 0;
}


int re89_dfa_view(const re89_context *c, re89_dfa_tables *out)
{
    re89_dfa_tables t;
    if (!c || !out || c->strategy != RE89_DFA) return -1;
    t.states = c->used; t.classes = c->p->classes; t.patterns = c->p->count;
    t.byte_class = c->p->cls; t.transition = c->trans;
    t.accepting = c->labels; t.productive = c->live;
    *out = t;
    return 0;
}
