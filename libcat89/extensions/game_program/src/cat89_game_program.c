#include "cat89.h"
#include "cat89/finset_expr.h"
#include "cat89/game.h"
#include <cat89/extension.h>
#include <cat89/game_program.h>
#include <float.h>
#include <stdlib.h>
#include <string.h>

struct cat89_game_program
{
    const cat89_game_program_desc *desc;
    cat89_game game;
    size_t cells;
    size_t *offsets;
    size_t mutable_cells;
    size_t *mutable_offsets;
    double scale;
};

struct cat89_game_state
{
    const cat89_game_program *program;
    size_t revision;
    size_t *values;
    cat89_expr_table *tables;
    cat89_game_action *legal;
    size_t legal_count;
    int legal_ready;
};

static cat89_status expr(const cat89_game_program *p, const cat89_game_state *s,
                         const cat89_game_program_expr *e, size_t type,
                         size_t *out)
{
    const cat89_game_program_desc *d = p->desc;
    if (!e || !e->nodes || !e->node_count)
        return CAT89_INVALID;
    if (e->nodes[e->node_count - 1].type != type)
        return CAT89_DOMAIN;
    return cat89_finset_expr_eval(
        d->domains, d->type_count, d->bool_type, e->nodes, e->node_count,
        e->operands, e->operand_count, NULL, 0, s ? s->tables : d->fields,
        d->field_count, s ? 1U : 0U, out, NULL);
}

static cat89_status boolean(const cat89_game_program *p,
                            const cat89_game_state *s,
                            const cat89_game_program_expr *e, size_t *out)
{
    return expr(p, s, e, p->desc->bool_type, out);
}

static void state_release(void *ctx, cat89_game_state *s)
{
    (void)ctx;
    if (s)
    {
        cat89_extension_free(NULL, s->legal);
        free(s->tables);
        free(s->values);
        free(s);
    }
}

static int is_mutable(const cat89_game_program *p, size_t i)
{
    return !p->desc->mutable_fields || p->desc->mutable_fields[i] != 0;
}

static cat89_status allocate_state(const cat89_game_program *p, size_t revision,
                                   cat89_game_state **out)
{
    cat89_game_state *s;
    size_t i;
    const cat89_game_program_desc *d = p->desc;
    *out = NULL;
    s = calloc(1, sizeof(*s));
    if (!s)
        return CAT89_NOMEM;
    s->program = p;
    s->revision = revision;
    s->values =
        malloc((p->mutable_cells ? p->mutable_cells : 1U) * sizeof(*s->values));
    s->tables =
        malloc((d->field_count ? d->field_count : 1U) * sizeof(*s->tables));
    if (!s->values || !s->tables)
    {
        state_release(NULL, s);
        return CAT89_NOMEM;
    }
    for (i = 0; i < d->field_count; ++i)
    {
        s->tables[i] = d->fields[i];
        if (is_mutable(p, i))
            s->tables[i].values = s->values + p->mutable_offsets[i];
    }
    *out = s;
    return CAT89_OK;
}

static cat89_status invariant(const cat89_game_program *p,
                              const cat89_game_state *s)
{
    size_t valid;
    cat89_status st;
    if (!p->desc->invariant)
        return CAT89_OK;
    st = boolean(p, s, p->desc->invariant, &valid);
    if (st != CAT89_OK)
        return st;
    return valid ? CAT89_OK : CAT89_DOMAIN;
}

static cat89_status raw_player(const cat89_game_program *p,
                               const cat89_game_state *s, size_t *out)
{
    size_t terminal;
    cat89_status st;
    if (!s || s->program != p)
        return CAT89_DOMAIN;
    st = boolean(p, s, p->desc->terminal, &terminal);
    if (st != CAT89_OK)
        return st;
    if (terminal)
    {
        *out = 2;
        return CAT89_OK;
    }
    if (s->revision >= p->desc->max_length)
        return CAT89_DOMAIN;
    return expr(p, s, p->desc->controller, p->desc->player_type, out);
}

static cat89_status initial(void *ctx, cat89_game_state **out)
{
    const cat89_game_program *p = ctx;
    cat89_game_state *s;
    size_t i, n;
    cat89_status st = allocate_state(p, 0, &s);
    *out = NULL;
    if (st != CAT89_OK)
        return st;
    for (i = 0; i < p->desc->field_count; ++i)
    {
        n = p->desc->fields[i].length;
        if (n && is_mutable(p, i))
            memcpy(s->values + p->mutable_offsets[i], p->desc->fields[i].values,
                   n * sizeof(*s->values));
    }
    st = invariant(p, s);
    if (st != CAT89_OK)
        state_release(NULL, s);
    else
        *out = s;
    return st;
}

static cat89_status successor(const cat89_game_program *p,
                              const cat89_game_state *s,
                              const cat89_game_program_action *a,
                              cat89_game_state **out)
{
    cat89_game_state *next;
    const cat89_game_program_write *w;
    size_t i, value, allowed;
    cat89_status st;
    *out = NULL;
    if (s->revision >= p->desc->max_length)
        return CAT89_DOMAIN;
    st = allocate_state(p, s->revision + 1, &next);
    if (st != CAT89_OK)
        return st;
    memcpy(next->values, s->values, p->mutable_cells * sizeof(*s->values));
    for (i = 0; st == CAT89_OK && i < a->write_count; ++i)
    {
        w = &a->writes[i];
        st = expr(p, s, w->value, p->desc->fields[w->field].type, &value);
        if (st == CAT89_OK)
            next->values[p->mutable_offsets[w->field] + w->cell] = value;
    }
    if (st == CAT89_OK && a->ensures)
    {
        st = boolean(p, next, a->ensures, &allowed);
        if (st == CAT89_OK && !allowed)
            st = CAT89_NOT_FOUND;
    }
    if (st == CAT89_OK)
        st = invariant(p, next);
    if (st == CAT89_OK)
        *out = next;
    else
        state_release(NULL, next);
    return st;
}

static cat89_status admitted(const cat89_game_program *p,
                             const cat89_game_state *s, size_t actor, size_t id,
                             int *yes)
{
    const cat89_game_program_action *a = &p->desc->actions[id];
    cat89_game_state *next;
    size_t flag;
    cat89_status st;
    *yes = 0;
    if (a->player != actor)
        return CAT89_OK;
    st = boolean(p, s, a->guard, &flag);
    if (st != CAT89_OK || !flag)
        return st;
    if (a->ensures)
    {
        st = successor(p, s, a, &next);
        if (st == CAT89_NOT_FOUND)
            return CAT89_OK;
        if (st != CAT89_OK)
            return st;
        state_release(NULL, next);
    }
    *yes = 1;
    return CAT89_OK;
}

/* Cache a complete legal menu on the immutable snapshot. The cache is
 * private mutable acceleration state; a program/session is single-threaded.
 * Publish only after every candidate has been checked successfully. */
static cat89_status resolve_actions(const cat89_game_program *p,
                                    cat89_game_state *s, size_t actor)
{
    size_t i;
    int yes;
    cat89_extension_vec v;
    cat89_status st = CAT89_OK;
    if (s->legal_ready)
        return CAT89_OK;
    cat89_extension_vec_init(&v, sizeof(cat89_game_action));
    for (i = 0; actor != 2 && i < p->desc->action_count; ++i)
    {
        st = admitted(p, s, actor, i, &yes);
        if (st != CAT89_OK)
            break;
        if (yes)
        {
            st = cat89_extension_vec_push(&v, NULL, &i);
            if (st != CAT89_OK)
                break;
        }
    }
    if (st != CAT89_OK)
    {
        cat89_extension_vec_free(&v, NULL);
        return st;
    }
    s->legal = v.data;
    s->legal_count = v.len;
    s->legal_ready = 1;
    return CAT89_OK;
}

static cat89_status player(void *ctx, const cat89_game_state *s, size_t *out)
{
    const cat89_game_program *p = ctx;
    cat89_status st = raw_player(p, s, out);
    if (st == CAT89_OK && *out != 2 && p->desc->terminal_no_actions)
    {
        st = resolve_actions(p, (cat89_game_state *)s, *out);
        if (st == CAT89_OK && !s->legal_count)
            *out = 2;
    }
    return st;
}

static cat89_status actions(void *ctx, const cat89_game_state *s,
                            cat89_game_action *ids, size_t cap, size_t *count)
{
    const cat89_game_program *p = ctx;
    size_t actor;
    cat89_status st = player(ctx, s, &actor);
    *count = 0;
    if (st != CAT89_OK || actor == 2)
        return st;
    st = resolve_actions(p, (cat89_game_state *)s, actor);
    if (st != CAT89_OK)
        return st;
    if (ids)
    {
        if (cap < s->legal_count)
            return CAT89_DOMAIN;
        if (s->legal_count)
            memcpy(ids, s->legal, s->legal_count * sizeof(*ids));
    }
    *count = s->legal_count;
    return CAT89_OK;
}

static cat89_status child(void *ctx, const cat89_game_state *s,
                          cat89_game_action id, cat89_game_state **out)
{
    const cat89_game_program *p = ctx;
    const cat89_game_program_action *a;
    size_t actor, flag;
    cat89_status st;
    *out = NULL;
    st = player(ctx, s, &actor);
    if (st != CAT89_OK)
        return st;
    if (actor == 2 || id >= p->desc->action_count)
        return CAT89_DOMAIN;
    a = &p->desc->actions[id];
    if (a->player != actor)
        return CAT89_DOMAIN;
    st = boolean(p, s, a->guard, &flag);
    if (st != CAT89_OK)
        return st;
    if (!flag)
        return CAT89_DOMAIN;
    st = successor(p, s, a, out);
    return st == CAT89_NOT_FOUND ? CAT89_DOMAIN : st;
}

static cat89_status returns(void *ctx, const cat89_game_state *s, double *v,
                            size_t n)
{
    const cat89_game_program *p = ctx;
    size_t a, b, actor;
    cat89_status st;
    if (n != 2 || !v)
        return CAT89_INVALID;
    st = player(ctx, s, &actor);
    if (st != CAT89_OK)
        return st;
    if (actor != 2)
        return CAT89_DOMAIN;
    st = boolean(p, s, p->desc->win[0], &a);
    if (st == CAT89_OK)
        st = boolean(p, s, p->desc->win[1], &b);
    if (st != CAT89_OK)
        return st;
    if (a && b)
        return CAT89_DOMAIN;
    v[0] = (double)a - (double)b;
    v[1] = -v[0];
    return CAT89_OK;
}

cat89_status cat89_game_program_evaluate(void *ctx, const cat89_game_state *s,
                                         double *v, size_t n)
{
    const cat89_game_program *p = ctx;
    size_t i, yes;
    double score = 0.0;
    cat89_status st;
    if (!p || !s || s->program != p || !v || n != 2)
        return CAT89_INVALID;
    for (i = 0; i < p->desc->feature_count; ++i)
    {
        st = boolean(p, s, p->desc->features[i].when, &yes);
        if (st != CAT89_OK)
            return st;
        if (yes)
            score += p->desc->features[i].weight / p->scale;
    }
    v[0] = score;
    v[1] = -score;
    return CAT89_OK;
}

static cat89_status validate_fields(cat89_game_program *p)
{
    const cat89_game_program_desc *d = p->desc;
    const cat89_expr_table *f;
    size_t i, j, n;
    cat89_status st;
    for (i = 0; i < d->field_count; ++i)
    {
        f = &d->fields[i];
        if (f->type >= d->type_count || (f->arity && !f->args) ||
            (f->length && !f->values))
            return CAT89_INVALID;
        n = 1;
        for (j = 0; j < f->arity; ++j)
        {
            if (f->args[j] >= d->type_count)
                return CAT89_DOMAIN;
            st = cat89_extension_size_mul(n, d->domains[f->args[j]], &n);
            if (st != CAT89_OK)
                return st;
        }
        if (n != f->length)
            return CAT89_DOMAIN;
        for (j = 0; j < n; ++j)
            if (f->values[j] >= d->domains[f->type])
                return CAT89_DOMAIN;
        if (d->mutable_fields && d->mutable_fields[i] > 1)
            return CAT89_DOMAIN;
        p->offsets[i] = p->cells;
        p->mutable_offsets[i] = p->mutable_cells;
        if (is_mutable(p, i))
        {
            st = cat89_extension_size_add(p->mutable_cells, n,
                                          &p->mutable_cells);
            if (st != CAT89_OK)
                return st;
        }
        st = cat89_extension_size_add(p->cells, n, &p->cells);
        if (st != CAT89_OK)
            return st;
    }
    return p->cells <= (size_t)-1 / sizeof(size_t) ? CAT89_OK : CAT89_DOMAIN;
}

static cat89_status validate_action(const cat89_game_program *p,
                                    const cat89_game_program_action *a)
{
    const cat89_game_program_write *w;
    size_t i, j;
    cat89_status st;
    if (a->player >= 2 || (a->write_count && !a->writes))
        return CAT89_DOMAIN;
    st = boolean(p, NULL, a->guard, NULL);
    if (st == CAT89_OK && a->ensures)
        st = boolean(p, NULL, a->ensures, NULL);
    for (i = 0; st == CAT89_OK && i < a->write_count; ++i)
    {
        w = &a->writes[i];
        if (w->field >= p->desc->field_count ||
            w->cell >= p->desc->fields[w->field].length ||
            !is_mutable(p, w->field))
            return CAT89_DOMAIN;
        for (j = 0; j < i; ++j)
            if (a->writes[j].field == w->field && a->writes[j].cell == w->cell)
                return CAT89_DOMAIN;
        st = expr(p, NULL, w->value, p->desc->fields[w->field].type, NULL);
    }
    return st;
}

static cat89_status validate_program(cat89_game_program *p)
{
    const cat89_game_program_desc *d = p->desc;
    size_t i;
    double weight;
    cat89_status st = validate_fields(p);
    if (st == CAT89_OK)
        st = expr(p, NULL, d->controller, d->player_type, NULL);
    if (st == CAT89_OK)
        st = boolean(p, NULL, d->terminal, NULL);
    if (st == CAT89_OK && d->invariant)
        st = boolean(p, NULL, d->invariant, NULL);
    for (i = 0; st == CAT89_OK && i < 2; ++i)
        st = boolean(p, NULL, d->win[i], NULL);
    for (i = 0; st == CAT89_OK && i < d->action_count; ++i)
        st = validate_action(p, &d->actions[i]);
    p->scale = 1.0;
    for (i = 0; st == CAT89_OK && i < d->feature_count; ++i)
    {
        weight = d->features[i].weight;
        if (!(weight >= -1000000.0 && weight <= 1000000.0))
            return CAT89_DOMAIN;
        p->scale += weight < 0 ? -weight : weight;
        st = boolean(p, NULL, d->features[i].when, NULL);
    }
    return st;
}

cat89_status cat89_game_program_new(const cat89_game_program_desc *d,
                                    cat89_game_program **out)
{
    cat89_game_program *p;
    cat89_status st;
    if (!out)
        return CAT89_INVALID;
    *out = NULL;
    if (!d || !d->domains || d->bool_type >= d->type_count ||
        d->player_type >= d->type_count || d->bool_type == d->player_type ||
        d->domains[d->bool_type] != 2 || d->domains[d->player_type] != 2 ||
        !d->actions || !d->action_count || !d->max_length ||
        (d->terminal_no_actions != 0 && d->terminal_no_actions != 1) ||
        (d->field_count && !d->fields) || (d->feature_count && !d->features) ||
        d->field_count > (size_t)-1 / sizeof(size_t) ||
        d->field_count > (size_t)-1 / sizeof(cat89_expr_table))
        return CAT89_INVALID;
    p = calloc(1, sizeof(*p));
    if (!p)
        return CAT89_NOMEM;
    p->desc = d;
    p->offsets =
        malloc((d->field_count ? d->field_count : 1U) * sizeof(*p->offsets));
    p->mutable_offsets = malloc((d->field_count ? d->field_count : 1U) *
                                sizeof(*p->mutable_offsets));
    if (!p->offsets || !p->mutable_offsets)
    {
        cat89_game_program_release(p);
        return CAT89_NOMEM;
    }
    st = validate_program(p);
    if (st != CAT89_OK)
    {
        cat89_game_program_release(p);
        return st;
    }
    p->game.ctx = p;
    p->game.player_count = 2;
    p->game.action_count = d->action_count;
    p->game.max_length = d->max_length;
    p->game.min_utility = -1;
    p->game.max_utility = 1;
    p->game.zero_sum = 1;
    p->game.initial = initial;
    p->game.release = state_release;
    p->game.player = player;
    p->game.actions = actions;
    p->game.child = child;
    p->game.returns = returns;
    *out = p;
    return CAT89_OK;
}

void cat89_game_program_release(cat89_game_program *p)
{
    if (p)
    {
        free(p->mutable_offsets);
        free(p->offsets);
        free(p);
    }
}

const cat89_game *cat89_game_program_game(const cat89_game_program *p)
{
    return p ? &p->game : NULL;
}

size_t cat89_game_program_cells(const cat89_game_program *p)
{
    return p ? p->cells : 0;
}

cat89_status cat89_game_program_state_new(cat89_game_program *p,
                                          const size_t *v, size_t n,
                                          size_t revision,
                                          cat89_game_state **out)
{
    cat89_game_state *s;
    size_t i, j, end;
    cat89_status st;
    if (!out)
        return CAT89_INVALID;
    *out = NULL;
    if (!p || (n && !v))
        return CAT89_INVALID;
    if (n != p->cells || revision > p->desc->max_length)
        return CAT89_DOMAIN;
    for (i = 0; i < p->desc->field_count; ++i)
    {
        end = p->offsets[i] + p->desc->fields[i].length;
        for (j = p->offsets[i]; j < end; ++j)
            if (v[j] >= p->desc->domains[p->desc->fields[i].type] ||
                (!is_mutable(p, i) &&
                 v[j] != p->desc->fields[i].values[j - p->offsets[i]]))
                return CAT89_DOMAIN;
    }
    st = allocate_state(p, revision, &s);
    if (st != CAT89_OK)
        return st;
    for (i = 0; i < p->desc->field_count; ++i)
        if (is_mutable(p, i) && p->desc->fields[i].length)
            memcpy(s->values + p->mutable_offsets[i], v + p->offsets[i],
                   p->desc->fields[i].length * sizeof(*v));
    st = invariant(p, s);
    if (st == CAT89_OK)
        *out = s;
    else
        state_release(NULL, s);
    return st;
}

cat89_status cat89_game_program_state_copy(const cat89_game_program *p,
                                           const cat89_game_state *s, size_t *v,
                                           size_t n, size_t *revision)
{
    size_t i;
    if (!p || !s || (n && !v) || !revision)
        return CAT89_INVALID;
    if (s->program != p || n != p->cells)
        return CAT89_DOMAIN;
    for (i = 0; i < p->desc->field_count; ++i)
        if (s->tables[i].length)
            memcpy(v + p->offsets[i], s->tables[i].values,
                   s->tables[i].length * sizeof(*v));
    *revision = s->revision;
    return CAT89_OK;
}

static cat89_status perft(cat89_game_program *p, const cat89_game_state *s,
                          size_t depth, size_t limit, size_t *expanded,
                          size_t *leaves)
{
    size_t actor, i, count, sub;
    cat89_game_state *next;
    cat89_status st;
    if (!depth)
    {
        *leaves = 1;
        return CAT89_OK;
    }
    *leaves = 0;
    if (limit && *expanded >= limit)
        return CAT89_NOT_FOUND;
    if (*expanded == (size_t)-1)
        return CAT89_DOMAIN;
    ++*expanded;
    st = player(p, s, &actor);
    if (st != CAT89_OK || actor == 2)
        return st;
    st = resolve_actions(p, (cat89_game_state *)s, actor);
    if (st != CAT89_OK)
        return st;
    if (depth == 1)
    {
        *leaves = s->legal_count;
        return CAT89_OK;
    }
    count = 0;
    for (i = 0; i < s->legal_count; ++i)
    {
        st = child(p, s, s->legal[i], &next);
        if (st != CAT89_OK)
            return st;
        st = perft(p, next, depth - 1, limit, expanded, &sub);
        state_release(NULL, next);
        if (st != CAT89_OK)
            return st;
        st = cat89_extension_size_add(count, sub, &count);
        if (st != CAT89_OK)
            return st;
    }
    *leaves = count;
    return CAT89_OK;
}

cat89_status cat89_game_program_perft(cat89_game_program *p,
                                      const cat89_game_state *s, size_t depth,
                                      size_t limit, size_t *leaves,
                                      size_t *expanded)
{
    size_t n = 0, e = 0;
    cat89_status st;
    if (!leaves || !expanded || leaves == expanded)
        return CAT89_INVALID;
    *leaves = *expanded = 0;
    if (!p || !s || s->program != p)
        return CAT89_INVALID;
    if (depth > 16)
        return CAT89_DOMAIN;
    st = perft(p, s, depth, limit, &e, &n);
    if (st == CAT89_OK)
    {
        *leaves = n;
        *expanded = e;
    }
    return st;
}
