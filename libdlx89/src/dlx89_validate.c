/* dlx89_validate.c - structural validation of a parsed program.
 *
 * Two rules beyond syntax:
 *   - every fact argument must be a constant;
 *   - every variable in a rule head must occur in the rule body.
 *
 * Implementation limits are checked separately.
 */

#include "dlx89.h"
#include <string.h>

#include "dlx89_priv.h"

static void fill_validate_error(dlx89_error *error, dlx89_status status,
                                dlx89_span span, size_t index)
{
    if (error == NULL)
    {
        return;
    }
    error->status = status;
    error->span = span;
    error->index = index;
}

static int str_eq(dlx89_str a, dlx89_str b)
{
    int same;

    if (a.len != b.len)
    {
        return 0;
    }
    same = memcmp(a.data, b.data, a.len);
    if (same != 0)
    {
        return 0;
    }
    return 1;
}

static int var_in_atom(dlx89_str v, const dlx89_atom *atom)
{
    size_t i;
    int here;

    for (i = 0; i < atom->arity; i = i + 1)
    {
        if (atom->terms[i].kind == DLX89_TERM_VARIABLE)
        {
            here = str_eq(v, atom->terms[i].name);
            if (here != 0)
            {
                return 1;
            }
        }
    }
    return 0;
}

static int var_in_body(dlx89_str v, const dlx89_clause *clause)
{
    size_t i;
    int here;

    for (i = 0; i < clause->body_count; i = i + 1)
    {
        here = var_in_atom(v, &clause->body[i]);
        if (here != 0)
        {
            return 1;
        }
    }
    return 0;
}

static dlx89_status check_fact_term(const dlx89_clause *clause, size_t i,
                                    dlx89_error *error)
{
    dlx89_span span;

    if (clause->head.terms[i].kind != DLX89_TERM_VARIABLE)
    {
        return DLX89_OK;
    }
    span = clause->head.terms[i].span;
    fill_validate_error(error, DLX89_EFACT, span, i);
    return DLX89_EFACT;
}

static dlx89_status check_fact(const dlx89_clause *clause, dlx89_error *error)
{
    size_t i;
    dlx89_status st;

    for (i = 0; i < clause->head.arity; i = i + 1)
    {
        st = check_fact_term(clause, i, error);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    return DLX89_OK;
}

static dlx89_status check_head_var(const dlx89_clause *clause, size_t i,
                                   dlx89_error *error)
{
    dlx89_span span;
    int found;

    if (clause->head.terms[i].kind != DLX89_TERM_VARIABLE)
    {
        return DLX89_OK;
    }
    found = var_in_body(clause->head.terms[i].name, clause);
    if (found != 0)
    {
        return DLX89_OK;
    }
    span = clause->head.terms[i].span;
    fill_validate_error(error, DLX89_EUNSAFE, span, i);
    return DLX89_EUNSAFE;
}

static dlx89_status check_rule(const dlx89_clause *clause, dlx89_error *error)
{
    size_t i;
    dlx89_status st;

    for (i = 0; i < clause->head.arity; i = i + 1)
    {
        st = check_head_var(clause, i, error);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    return DLX89_OK;
}

static dlx89_status check_clause(const dlx89_clause *clause, dlx89_error *error)
{
    dlx89_status st;

    if (clause->is_rule == 0)
    {
        st = check_fact(clause, error);
        return st;
    }
    st = check_rule(clause, error);
    return st;
}

dlx89_status dlx89_priv_validate(const dlx89_program *program,
                                 dlx89_error *error)
{
    size_t i;
    dlx89_status st;

    for (i = 0; i < program->clause_count; i = i + 1)
    {
        st = check_clause(program->clauses[i], error);
        if (st != DLX89_OK)
        {
            return st;
        }
    }
    return DLX89_OK;
}
