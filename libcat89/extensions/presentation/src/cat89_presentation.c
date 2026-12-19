#include "cat89.h"
#include <cat89/extension.h>
#include <cat89/presentation.h>
#include <string.h>

struct cat89_presentation
{
    unsigned long refs;
    cat89_allocator allocator;
    size_t objects;
    cat89_extension_vec graph;
    cat89_extension_vec relations;
};

static cat89_status copy_word(const cat89_allocator *a, const size_t *edges,
                              size_t n, const size_t **out)
{
    size_t bytes;
    size_t *copy;
    cat89_status st;

    *out = NULL;
    if (n == 0)
    {
        return CAT89_OK;
    }
    if (edges == NULL)
    {
        return CAT89_INVALID;
    }
    st = cat89_extension_size_mul(n, sizeof(size_t), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    copy = cat89_extension_alloc(a, bytes);
    if (copy == NULL)
    {
        return CAT89_NOMEM;
    }
    memcpy(copy, edges, bytes);
    *out = copy;
    return CAT89_OK;
}

static void free_word(const cat89_allocator *a, const size_t *word)
{
    if (word != NULL)
    {
        cat89_extension_free(a, (void *)word);
    }
}

size_t cat89_presentation_object_count(const cat89_presentation *p)
{
    return p == NULL ? 0 : p->objects;
}

size_t cat89_presentation_edge_count(const cat89_presentation *p)
{
    return p == NULL ? 0 : p->graph.len;
}

size_t cat89_presentation_equation_count(const cat89_presentation *p)
{
    return p == NULL ? 0 : p->relations.len;
}

cat89_status cat89_presentation_edge_at(const cat89_presentation *p,
                                        size_t index,
                                        cat89_presentation_edge *out)
{
    const cat89_presentation_edge *edge;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    out->source = 0;
    out->target = 0;
    if (p == NULL)
    {
        return CAT89_INVALID;
    }
    edge = cat89_extension_vec_at(&p->graph, index);
    if (edge == NULL)
    {
        return CAT89_INVALID;
    }
    *out = *edge;
    return CAT89_OK;
}

cat89_status cat89_presentation_equation_at(const cat89_presentation *p,
                                            size_t index,
                                            cat89_presentation_equation *out)
{
    const cat89_presentation_equation *relation;
    static const cat89_presentation_equation empty = {{0, 0, NULL},
                                                      {0, 0, NULL}};

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = empty;
    if (p == NULL)
    {
        return CAT89_INVALID;
    }
    relation = cat89_extension_vec_at(&p->relations, index);
    if (relation == NULL)
    {
        return CAT89_INVALID;
    }
    *out = *relation;
    return CAT89_OK;
}

cat89_status cat89_presentation_target(const cat89_presentation *p,
                                       const cat89_presentation_path *path,
                                       size_t *out)
{
    size_t current;
    size_t i;
    const cat89_presentation_edge *edge;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = 0;
    if (p == NULL || path == NULL || path->source >= p->objects ||
        (path->length != 0 && path->edges == NULL))
    {
        return CAT89_INVALID;
    }
    current = path->source;
    for (i = 0; i < path->length; ++i)
    {
        edge = cat89_extension_vec_at(&p->graph, path->edges[i]);
        if (edge == NULL)
        {
            return CAT89_INVALID;
        }
        if (edge->source != current)
        {
            return CAT89_DOMAIN;
        }
        current = edge->target;
    }
    *out = current;
    return CAT89_OK;
}

static cat89_status append_equation(cat89_presentation *p,
                                    const cat89_presentation_equation *input)
{
    cat89_presentation_equation eq = *input;
    size_t a;
    size_t b;
    cat89_status st;

    st = cat89_presentation_target(p, &eq.left, &a);
    if (st == CAT89_OK)
    {
        st = cat89_presentation_target(p, &eq.right, &b);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    if (a != b || eq.left.source != eq.right.source)
    {
        return CAT89_DOMAIN;
    }
    eq.left.edges = NULL;
    eq.right.edges = NULL;
    st = copy_word(&p->allocator, input->left.edges, input->left.length,
                   &eq.left.edges);
    if (st == CAT89_OK)
    {
        st = copy_word(&p->allocator, input->right.edges, input->right.length,
                       &eq.right.edges);
    }
    if (st == CAT89_OK)
    {
        st = cat89_extension_vec_push(&p->relations, &p->allocator, &eq);
    }
    if (st != CAT89_OK)
    {
        free_word(&p->allocator, eq.left.edges);
        free_word(&p->allocator, eq.right.edges);
    }
    return st;
}

cat89_status cat89_presentation_new(
    size_t objects, size_t edges, const cat89_presentation_edge *graph,
    size_t equations, const cat89_presentation_equation *relations,
    const cat89_allocator *allocator, cat89_presentation **out)
{
    cat89_presentation *p;
    cat89_status st = CAT89_OK;
    size_t i;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if ((edges != 0 && graph == NULL) || (equations != 0 && relations == NULL))
    {
        return CAT89_INVALID;
    }
    if (allocator == NULL)
    {
        allocator = cat89_allocator_default();
    }
    if (allocator->alloc == NULL || allocator->free == NULL)
    {
        return CAT89_INVALID;
    }
    p = cat89_extension_alloc(allocator, sizeof(*p));
    if (p == NULL)
    {
        return CAT89_NOMEM;
    }
    p->refs = 1;
    p->allocator = *allocator;
    p->objects = objects;
    cat89_extension_vec_init(&p->graph, sizeof(cat89_presentation_edge));
    cat89_extension_vec_init(&p->relations,
                             sizeof(cat89_presentation_equation));
    for (i = 0; i < edges && st == CAT89_OK; ++i)
    {
        if (graph[i].source >= objects || graph[i].target >= objects)
        {
            st = CAT89_DOMAIN;
        }
        else
        {
            st = cat89_extension_vec_push(&p->graph, allocator, &graph[i]);
        }
    }
    for (i = 0; i < equations && st == CAT89_OK; ++i)
    {
        st = append_equation(p, &relations[i]);
    }
    if (st != CAT89_OK)
    {
        cat89_presentation_release(p);
        return st;
    }
    *out = p;
    return CAT89_OK;
}

cat89_status cat89_presentation_retain(cat89_presentation *p)
{
    return p == NULL ? CAT89_INVALID : cat89_extension_ref_inc(&p->refs);
}

void cat89_presentation_release(cat89_presentation *p)
{
    size_t i;
    const cat89_presentation_equation *eq;
    cat89_allocator a;

    if (p == NULL || !cat89_extension_ref_dec(&p->refs))
    {
        return;
    }
    a = p->allocator;
    for (i = 0; i < p->relations.len; ++i)
    {
        eq = cat89_extension_vec_at(&p->relations, i);
        free_word(&a, eq->left.edges);
        free_word(&a, eq->right.edges);
    }
    cat89_extension_vec_free(&p->relations, &a);
    cat89_extension_vec_free(&p->graph, &a);
    cat89_extension_free(&a, p);
}

static int same_word(const cat89_presentation_path *a,
                     const cat89_presentation_path *b)
{
    size_t i;

    if (a->source != b->source || a->length != b->length)
    {
        return 0;
    }
    for (i = 0; i < a->length; ++i)
    {
        if (a->edges[i] != b->edges[i])
        {
            return 0;
        }
    }
    return 1;
}

struct search
{
    const cat89_presentation *p;
    const cat89_presentation_path *goal;
    cat89_extension_vec words;
    size_t max_length;
    size_t max_states;
    int omitted;
    int found;
};

static void search_free(struct search *s)
{
    size_t i;
    const cat89_presentation_path *path;

    for (i = 0; i < s->words.len; ++i)
    {
        path = cat89_extension_vec_at(&s->words, i);
        free_word(&s->p->allocator, path->edges);
    }
    cat89_extension_vec_free(&s->words, &s->p->allocator);
}

/* Ownership of word transfers to this function on every return. */
static cat89_status admit(struct search *s, cat89_presentation_path word)
{
    size_t i;
    const cat89_presentation_path *old;
    cat89_status st = CAT89_OK;

    if (same_word(&word, s->goal))
    {
        s->found = 1;
    }
    else
    {
        for (i = 0; i < s->words.len; ++i)
        {
            old = cat89_extension_vec_at(&s->words, i);
            if (same_word(old, &word))
            {
                break;
            }
        }
        if (i == s->words.len)
        {
            if (s->words.len == s->max_states)
            {
                s->omitted = 1;
            }
            else
            {
                st = cat89_extension_vec_push(&s->words, &s->p->allocator,
                                              &word);
                if (st == CAT89_OK)
                {
                    return st;
                }
            }
        }
    }
    free_word(&s->p->allocator, word.edges);
    return st;
}

static cat89_status replace_word(struct search *s,
                                 const cat89_presentation_path *word,
                                 size_t pos, size_t remove,
                                 const cat89_presentation_path *rhs)
{
    cat89_presentation_path next;
    size_t *edges = NULL;
    size_t bytes;
    size_t i;
    size_t n;
    cat89_status st;

    st = cat89_extension_size_add(word->length - remove, rhs->length, &n);
    if (st != CAT89_OK || n > s->max_length)
    {
        s->omitted = 1;
        return CAT89_OK;
    }
    if (n != 0)
    {
        st = cat89_extension_size_mul(n, sizeof(size_t), &bytes);
        if (st != CAT89_OK)
        {
            return st;
        }
        edges = cat89_extension_alloc(&s->p->allocator, bytes);
        if (edges == NULL)
        {
            return CAT89_NOMEM;
        }
    }
    for (i = 0; i < pos; ++i)
    {
        edges[i] = word->edges[i];
    }
    for (i = 0; i < rhs->length; ++i)
    {
        edges[pos + i] = rhs->edges[i];
    }
    for (i = pos + remove; i < word->length; ++i)
    {
        edges[i - remove + rhs->length] = word->edges[i];
    }
    next.source = word->source;
    next.length = n;
    next.edges = edges;
    return admit(s, next);
}

static cat89_status apply_rule(struct search *s,
                               const cat89_presentation_path *word,
                               const cat89_presentation_path *lhs,
                               const cat89_presentation_path *rhs)
{
    size_t pos = 0;
    size_t i;
    size_t current = word->source;
    const cat89_presentation_edge *edge;
    cat89_status st;

    if (lhs->length > word->length)
    {
        return CAT89_OK;
    }
    for (;;)
    {
        if (current == lhs->source)
        {
            for (i = 0; i < lhs->length; ++i)
            {
                if (word->edges[pos + i] != lhs->edges[i])
                {
                    break;
                }
            }
            if (i == lhs->length)
            {
                st = replace_word(s, word, pos, lhs->length, rhs);
                if (st != CAT89_OK || s->found)
                {
                    return st;
                }
            }
        }
        if (pos == word->length - lhs->length)
        {
            break;
        }
        edge = cat89_extension_vec_at(&s->p->graph, word->edges[pos]);
        current = edge->target;
        ++pos;
    }
    return CAT89_OK;
}

static cat89_status expand(struct search *s, cat89_presentation_path word)
{
    size_t i;
    const cat89_presentation_equation *eq;
    cat89_status st = CAT89_OK;

    for (i = 0; i < s->p->relations.len && !s->found && st == CAT89_OK; ++i)
    {
        eq = cat89_extension_vec_at(&s->p->relations, i);
        st = apply_rule(s, &word, &eq->left, &eq->right);
        if (st == CAT89_OK && !s->found)
        {
            st = apply_rule(s, &word, &eq->right, &eq->left);
        }
    }
    return st;
}

cat89_status cat89_presentation_compare(const cat89_presentation *p,
                                        const cat89_presentation_path *a,
                                        const cat89_presentation_path *b,
                                        size_t max_length, size_t max_states,
                                        cat89_presentation_result *out)
{
    size_t x;
    size_t y;
    size_t i;
    cat89_presentation_path initial;
    struct search s;
    cat89_status st;

    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = CAT89_PRESENTATION_UNKNOWN;
    st = cat89_presentation_target(p, a, &x);
    if (st == CAT89_OK)
    {
        st = cat89_presentation_target(p, b, &y);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    if (same_word(a, b))
    {
        *out = CAT89_PRESENTATION_EQUAL;
        return CAT89_OK;
    }
    if (a->source != b->source || x != y || p->relations.len == 0)
    {
        *out = CAT89_PRESENTATION_DISTINCT;
        return CAT89_OK;
    }
    if (max_states == 0 || a->length > max_length || b->length > max_length)
    {
        return CAT89_OK;
    }
    s.p = p;
    s.goal = b;
    s.max_length = max_length;
    s.max_states = max_states;
    s.omitted = 0;
    s.found = 0;
    cat89_extension_vec_init(&s.words, sizeof(cat89_presentation_path));
    initial = *a;
    st = copy_word(&p->allocator, a->edges, a->length, &initial.edges);
    if (st == CAT89_OK)
    {
        st = admit(&s, initial);
    }
    for (i = 0; st == CAT89_OK && !s.found && i < s.words.len; ++i)
    {
        const cat89_presentation_path *word =
            cat89_extension_vec_at(&s.words, i);

        st = expand(&s, *word);
    }
    if (st == CAT89_OK)
    {
        if (s.found)
        {
            *out = CAT89_PRESENTATION_EQUAL;
        }
        else if (!s.omitted)
        {
            *out = CAT89_PRESENTATION_DISTINCT;
        }
    }
    search_free(&s);
    return st;
}
