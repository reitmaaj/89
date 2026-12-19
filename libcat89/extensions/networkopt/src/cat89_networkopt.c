#include "cat89.h"
#include "cat89/optimization.h"
#include <cat89/extension.h>
#include <cat89/networkopt.h>
#include <stddef.h>

#include <float.h>

typedef struct incidence
{
    size_t *start;
    size_t *next;
    size_t *columns;
    double *values;
} incidence;

static cat89_status allocate_array(const cat89_allocator *a, size_t count,
                                   size_t width, void **out)
{
    size_t bytes;
    cat89_status s;
    *out = NULL;
    s = cat89_extension_size_mul(count, width, &bytes);
    if (s != CAT89_OK)
    {
        return s;
    }
    *out = cat89_extension_alloc(a, bytes);
    return *out ? CAT89_OK : CAT89_NOMEM;
}

static void incidence_clear(incidence *m, const cat89_allocator *a)
{
    cat89_extension_free(a, m->start);
    cat89_extension_free(a, m->next);
    cat89_extension_free(a, m->columns);
    cat89_extension_free(a, m->values);
}

static cat89_status incidence_allocate(incidence *m, size_t nodes, size_t arcs,
                                       const cat89_allocator *a)
{
    size_t starts;
    size_t entries;
    void *p;
    cat89_status s = cat89_extension_size_add(nodes, 1, &starts);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = cat89_extension_size_mul(arcs, 2, &entries);
    if (s != CAT89_OK)
    {
        return s;
    }
    s = allocate_array(a, starts, sizeof(size_t), &p);
    m->start = p;
    if (s == CAT89_OK)
    {
        s = allocate_array(a, nodes, sizeof(size_t), &p);
        m->next = p;
    }
    if (s == CAT89_OK)
    {
        s = allocate_array(a, entries, sizeof(size_t), &p);
        m->columns = p;
    }
    if (s == CAT89_OK)
    {
        s = allocate_array(a, entries, sizeof(double), &p);
        m->values = p;
    }
    return s;
}

static void put_entry(incidence *m, size_t node, size_t column, double value)
{
    size_t i = m->next[node]++;
    m->columns[i] = column;
    m->values[i] = value;
}

static void incidence_fill(incidence *m, size_t nodes, size_t arcs,
                           const cat89_networkopt_arc *arc)
{
    size_t i;
    for (i = 0; i <= nodes; ++i)
    {
        m->start[i] = 0;
    }
    for (i = 0; i < arcs; ++i)
    {
        if (arc[i].tail != arc[i].head)
        {
            ++m->start[arc[i].tail + 1];
            ++m->start[arc[i].head + 1];
        }
    }
    for (i = 0; i < nodes; ++i)
    {
        m->start[i + 1] += m->start[i];
        m->next[i] = m->start[i];
    }
    for (i = 0; i < arcs; ++i)
    {
        if (arc[i].tail != arc[i].head)
        {
            put_entry(m, arc[i].tail, i, -1.0);
            put_entry(m, arc[i].head, i, 1.0);
        }
    }
}

static cat89_status add_balances(cat89_opt_problem *p, const incidence *m,
                                 size_t nodes, const double *balance)
{
    size_t i;
    cat89_status s;
    cat89_opt_row r = {{1, 1, 0.0, 0.0}, 0, NULL, NULL};
    for (i = 0; i < nodes; ++i)
    {
        r.bounds.lower = balance[i];
        r.bounds.upper = balance[i];
        r.count = m->start[i + 1] - m->start[i];
        r.columns = m->columns + m->start[i];
        r.values = m->values + m->start[i];
        s = cat89_opt_add_row(p, &r);
        if (s != CAT89_OK)
        {
            return s;
        }
    }
    return CAT89_OK;
}

static int valid_allocator(const cat89_allocator *a)
{
    return !a || (a->alloc && a->realloc && a->free);
}

cat89_status cat89_networkopt_model(size_t nodes, const double *balance,
                                    size_t arcs,
                                    const cat89_networkopt_arc *arc,
                                    const cat89_allocator *allocator,
                                    cat89_opt_problem **out)
{
    incidence m = {NULL, NULL, NULL, NULL};
    cat89_opt_problem *p = NULL;
    size_t i;
    size_t id;
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if ((nodes && !balance) || (arcs && !arc) || !valid_allocator(allocator))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < arcs; ++i)
    {
        if (arc[i].tail >= nodes || arc[i].head >= nodes ||
            !arc[i].flow.bounds.has_lower || arc[i].flow.bounds.lower < 0.0)
        {
            return CAT89_INVALID;
        }
    }
    s = cat89_opt_new(allocator, CAT89_OPT_MINIMIZE, 0.0, &p);
    if (s != CAT89_OK)
    {
        return s;
    }
    for (i = 0; i < arcs && s == CAT89_OK; ++i)
    {
        s = cat89_opt_add_variable(p, &arc[i].flow, &id);
    }
    if (s == CAT89_OK)
    {
        s = incidence_allocate(&m, nodes, arcs, allocator);
    }
    if (s == CAT89_OK)
    {
        incidence_fill(&m, nodes, arcs, arc);
        s = add_balances(p, &m, nodes, balance);
    }
    incidence_clear(&m, allocator);
    if (s != CAT89_OK)
    {
        cat89_opt_release(p);
        return s;
    }
    *out = p;
    return CAT89_OK;
}

static void assignment_fill(size_t left, size_t right, size_t edges,
                            const cat89_networkopt_choice *choice, size_t sink,
                            cat89_networkopt_arc *arc, double *balance)
{
    size_t i;
    const cat89_opt_variable unit = {{1, 1, 0.0, 1.0}, 0.0, 1};
    for (i = 0; i < left; ++i)
    {
        balance[i] = -1.0;
    }
    for (i = 0; i < right; ++i)
    {
        balance[left + i] = 0.0;
        arc[edges + i].tail = left + i;
        arc[edges + i].head = sink;
        arc[edges + i].flow = unit;
    }
    balance[sink] = (double)left;
    for (i = 0; i < edges; ++i)
    {
        arc[i].tail = choice[i].left;
        arc[i].head = left + choice[i].right;
        arc[i].flow = unit;
        arc[i].flow.cost = choice[i].cost;
    }
}

cat89_status cat89_networkopt_assignment(size_t left, size_t right,
                                         size_t edges,
                                         const cat89_networkopt_choice *choice,
                                         const cat89_allocator *allocator,
                                         cat89_opt_problem **out)
{
    size_t i;
    size_t sink;
    size_t nodes;
    size_t arcs;
    cat89_networkopt_arc *arc;
    double *balance;
    void *p;
    cat89_status s;
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = NULL;
    if ((edges && !choice) || !valid_allocator(allocator))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < edges; ++i)
    {
        if (choice[i].left >= left || choice[i].right >= right ||
            !(choice[i].cost >= -DBL_MAX && choice[i].cost <= DBL_MAX))
        {
            return CAT89_INVALID;
        }
    }
    /* Reject dimensions whose count cannot be represented exactly as
     * double; a conservative portable upper bound suffices. */
    if ((double)left > 16777216.0)
    {
        return CAT89_NOT_SUPPORTED;
    }
    s = cat89_extension_size_add(left, right, &sink);
    if (s == CAT89_OK)
    {
        s = cat89_extension_size_add(sink, 1, &nodes);
    }
    if (s == CAT89_OK)
    {
        s = cat89_extension_size_add(edges, right, &arcs);
    }
    if (s != CAT89_OK)
    {
        return s;
    }
    s = allocate_array(allocator, nodes, sizeof(double), &p);
    balance = p;
    if (s != CAT89_OK)
    {
        return s;
    }
    s = allocate_array(allocator, arcs, sizeof(*arc), &p);
    arc = p;
    if (s == CAT89_OK)
    {
        assignment_fill(left, right, edges, choice, sink, arc, balance);
        s = cat89_networkopt_model(nodes, balance, arcs, arc, allocator, out);
    }
    cat89_extension_free(allocator, balance);
    cat89_extension_free(allocator, arc);
    return s;
}
