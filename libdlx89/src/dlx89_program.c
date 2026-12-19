/* dlx89_program.c - program ownership and read-only views.
 *
 * One dlx89_program owns its clause array and every atom array, term array,
 * and byte string reachable from it. All of these live in an arena of chunks,
 * so destruction is a single walk of the chunk list.
 */

#include "dlx89.h"
#include <string.h>

#include "dlx89_priv.h"

GREEN_PURE
static size_t cap_double(size_t cap)
{
    return cap + cap;
}

static dlx89_status clause_grow(dlx89_program *program)
{
    size_t cap;
    size_t bytes;
    dlx89_clause **p;

    if (program->clause_count < program->clause_cap)
    {
        return DLX89_OK;
    }
    cap = program->clause_cap;
    if (cap == 0)
    {
        cap = 8;
    }
    while (cap <= program->clause_count)
    {
        cap = cap_double(cap);
    }
    bytes = cap * sizeof(dlx89_clause *);
    p = dlx89_priv_realloc(&program->alloc, program->clauses, bytes);
    if (p == NULL)
    {
        return DLX89_ENOMEM;
    }
    program->clauses = p;
    program->clause_cap = cap;
    return DLX89_OK;
}

static void clear_clause(dlx89_clause *c)
{
    c->is_rule = 0;
    c->head.predicate.data = NULL;
    c->head.predicate.len = 0;
    c->head.arity = 0;
    c->head.terms = NULL;
    c->head.span.begin.byte = 0;
    c->head.span.begin.line = 0;
    c->head.span.begin.column = 0;
    c->head.span.end = c->head.span.begin;
    c->body_count = 0;
    c->body = NULL;
    c->span.begin = c->head.span.begin;
    c->span.end = c->head.span.begin;
}

void *dlx89_priv_arena_alloc(dlx89_program *program, size_t size)
{
    dlx89_arena_node *node;
    void *payload;
    size_t bytes;

    if (size == 0)
    {
        size = 1;
    }
    bytes = sizeof(*node) + size;
    node = dlx89_priv_malloc(&program->alloc, bytes);
    if (node == NULL)
    {
        return NULL;
    }
    node->next = program->chunks;
    program->chunks = node;
    payload = node + 1;
    return payload;
}

static void set_program_alloc(dlx89_program *p, const dlx89_alloc *alloc)
{
    if (alloc == NULL)
    {
        dlx89_alloc_init(&p->alloc);
        return;
    }
    p->alloc = *alloc;
}

dlx89_status dlx89_priv_program_new(const dlx89_alloc *alloc,
                                    dlx89_program **out)
{
    dlx89_program *p;

    *out = NULL;
    p = dlx89_priv_malloc(alloc, sizeof(*p));
    if (p == NULL)
    {
        return DLX89_ENOMEM;
    }
    set_program_alloc(p, alloc);
    p->clauses = NULL;
    p->clause_count = 0;
    p->clause_cap = 0;
    p->chunks = NULL;
    *out = p;
    return DLX89_OK;
}

dlx89_status dlx89_priv_clause_append(dlx89_program *program,
                                      dlx89_clause **out)
{
    dlx89_clause *c;
    dlx89_status st;

    st = clause_grow(program);
    if (st != DLX89_OK)
    {
        return st;
    }
    c = dlx89_priv_arena_alloc(program, sizeof(*c));
    if (c == NULL)
    {
        return DLX89_ENOMEM;
    }
    clear_clause(c);
    program->clauses[program->clause_count] = c;
    program->clause_count = program->clause_count + 1;
    *out = c;
    return DLX89_OK;
}

dlx89_status dlx89_priv_bytes_dup(dlx89_program *program,
                                  const unsigned char *bytes, size_t n,
                                  unsigned char **out)
{
    unsigned char *copy;

    *out = NULL;
    if (n == 0)
    {
        return DLX89_OK;
    }
    copy = dlx89_priv_arena_alloc(program, n);
    if (copy == NULL)
    {
        return DLX89_ENOMEM;
    }
    memcpy(copy, bytes, n);
    *out = copy;
    return DLX89_OK;
}

static void drop_chunk(dlx89_program *program)
{
    dlx89_arena_node *node;

    node = program->chunks;
    program->chunks = node->next;
    dlx89_priv_free(&program->alloc, node);
}

void dlx89_priv_program_free(dlx89_program *program)
{
    if (program == NULL)
    {
        return;
    }
    while (program->chunks != NULL)
    {
        drop_chunk(program);
    }
    dlx89_priv_free(&program->alloc, program->clauses);
    dlx89_priv_free(&program->alloc, program);
}

void dlx89_program_destroy(dlx89_program *program)
{
    dlx89_priv_program_free(program);
}

size_t dlx89_program_clause_count(const dlx89_program *program)
{
    if (program == NULL)
    {
        return 0;
    }
    return program->clause_count;
}

const dlx89_clause *dlx89_program_clause_at(const dlx89_program *program,
                                            size_t index)
{
    if (program == NULL)
    {
        return NULL;
    }
    if (index >= program->clause_count)
    {
        return NULL;
    }
    return program->clauses[index];
}
