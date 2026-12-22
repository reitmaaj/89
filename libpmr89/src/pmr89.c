#include <pmr89.h>

#include <stdlib.h>

#define PMR89_SIZE_MAX ((size_t)-1)

struct pmr89_state
{
    pmr89_fact *facts;
    size_t count;
    size_t capacity;
};

static pmr89_status allocate(size_t n, size_t width, void **out)
{
    void *p;

    if (n > PMR89_SIZE_MAX / width)
    {
        return PMR89_EOVERFLOW;
    }
    p = n == 0 ? NULL : malloc(n * width);
    if (n != 0 && p == NULL)
    {
        return PMR89_ENOMEM;
    }
    *out = p;
    return PMR89_OK;
}

static unsigned long variable(pmr89_term term)
{
    /* Avoid negating LONG_MIN. */
    return (unsigned long)(-(term + 1));
}

static int atom_valid(const pmr89_atom *atom, size_t nvars)
{
    size_t i;

    if (atom->arity != 0 && atom->terms == NULL)
    {
        return 0;
    }
    for (i = 0; i < atom->arity; ++i)
    {
        if (atom->terms[i] < 0 && variable(atom->terms[i]) >= nvars)
        {
            return 0;
        }
    }
    return 1;
}

static int same_shape(const pmr89_atom *a, const pmr89_atom *b)
{
    return a->predicate == b->predicate && a->arity == b->arity;
}

static int resolve(pmr89_term term, const pmr89_term *binding, pmr89_term *out)
{
    if (term < 0)
    {
        if (binding == NULL)
        {
            return 0;
        }
        term = binding[(size_t)variable(term)];
    }
    *out = term;
    return 1;
}

static size_t lookup(const pmr89_state *state, const pmr89_atom *atom,
                     const pmr89_term *binding)
{
    const pmr89_atom *candidate;
    pmr89_term term;
    size_t i;
    size_t j;

    for (i = 0; i < state->count; ++i)
    {
        candidate = &state->facts[i].atom;
        if (!same_shape(candidate, atom))
        {
            continue;
        }
        for (j = 0; j < atom->arity; ++j)
        {
            if (candidate->terms == NULL || atom->terms == NULL ||
                !resolve(atom->terms[j], binding, &term) ||
                candidate->terms[j] != term)
            {
                break;
            }
        }
        if (j == atom->arity)
        {
            break;
        }
    }
    return i;
}

static pmr89_status reserve(pmr89_state *state)
{
    size_t max;
    size_t capacity;
    void *p;

    if (state->count < state->capacity)
    {
        return PMR89_OK;
    }
    max = PMR89_SIZE_MAX / sizeof(*state->facts);
    if (state->count == max)
    {
        return PMR89_EOVERFLOW;
    }
    capacity = state->capacity == 0 ? 1 : state->capacity;
    capacity = capacity > max / 2 ? max : capacity * 2;
    p = realloc(state->facts, capacity * sizeof(*state->facts));
    if (p == NULL)
    {
        return PMR89_ENOMEM;
    }
    state->facts = p;
    state->capacity = capacity;
    return PMR89_OK;
}

static pmr89_status add(pmr89_state *state, const pmr89_atom *atom,
                        const pmr89_term *binding, size_t count)
{
    pmr89_status status;
    pmr89_term *terms;
    void *p;
    size_t i;
    size_t j;

    if (count == 0)
    {
        return PMR89_OK;
    }
    i = lookup(state, atom, binding);
    if (i < state->count)
    {
        if (count > PMR89_SIZE_MAX - state->facts[i].count)
        {
            return PMR89_EOVERFLOW;
        }
        state->facts[i].count += count;
        return PMR89_OK;
    }
    status = allocate(atom->arity, sizeof(*terms), &p);
    if (status != PMR89_OK)
    {
        return status;
    }
    terms = p;
    for (j = 0; j < atom->arity; ++j)
    {
        if (terms == NULL || atom->terms == NULL ||
            !resolve(atom->terms[j], binding, &terms[j]))
        {
            free(terms);
            return PMR89_EINVAL;
        }
    }
    status = reserve(state);
    if (status != PMR89_OK)
    {
        free(terms);
        return status;
    }
    state->facts[i].atom.predicate = atom->predicate;
    state->facts[i].atom.arity = atom->arity;
    state->facts[i].atom.terms = terms;
    state->facts[i].count = count;
    ++state->count;
    return PMR89_OK;
}

void pmr89_state_free(pmr89_state *state)
{
    size_t i;

    if (state != NULL)
    {
        for (i = 0; i < state->count; ++i)
        {
            free((void *)state->facts[i].atom.terms);
        }
        free(state->facts);
        free(state);
    }
}

pmr89_status pmr89_state_new(const pmr89_fact *facts, size_t count,
                             pmr89_state **out)
{
    pmr89_state *state;
    pmr89_status status;
    size_t i;

    if (out == NULL || (count != 0 && facts == NULL))
    {
        return PMR89_EINVAL;
    }
    state = malloc(sizeof(*state));
    if (state == NULL)
    {
        return PMR89_ENOMEM;
    }
    state->facts = NULL;
    state->count = 0;
    state->capacity = 0;
    for (i = 0; i < count; ++i)
    {
        if (!atom_valid(&facts[i].atom, 0))
        {
            pmr89_state_free(state);
            return PMR89_EINVAL;
        }
        status = add(state, &facts[i].atom, NULL, facts[i].count);
        if (status != PMR89_OK)
        {
            pmr89_state_free(state);
            return status;
        }
    }
    *out = state;
    return PMR89_OK;
}

const pmr89_fact *pmr89_state_facts(const pmr89_state *state, size_t *count)
{
    *count = state->count;
    return state->facts;
}

/* Check range restriction without allocating a variable set. */
static pmr89_status rule_valid(const pmr89_rule *rule)
{
    size_t i;
    size_t j;
    size_t v;
    size_t occurrences;
    int found;
    pmr89_term term;

    if (rule == NULL || (rule->nlhs != 0 && rule->lhs == NULL) ||
        (rule->nrhs != 0 && rule->rhs == NULL))
    {
        return PMR89_EINVAL;
    }
    occurrences = 0;
    for (i = 0; i < rule->nlhs; ++i)
    {
        if (!atom_valid(&rule->lhs[i], rule->nvars))
        {
            return PMR89_EINVAL;
        }
        for (j = 0; j < rule->lhs[i].arity; ++j)
        {
            if (rule->lhs[i].terms[j] < 0 && occurrences < rule->nvars)
            {
                ++occurrences;
            }
        }
    }
    if (occurrences < rule->nvars)
    {
        return PMR89_EINVAL;
    }
    for (i = 0; i < rule->nrhs; ++i)
    {
        if (!atom_valid(&rule->rhs[i], rule->nvars))
        {
            return PMR89_EINVAL;
        }
    }
    for (v = 0; v < rule->nvars; ++v)
    {
        found = 0;
        for (i = 0; i < rule->nlhs && !found; ++i)
        {
            for (j = 0; j < rule->lhs[i].arity; ++j)
            {
                term = rule->lhs[i].terms[j];
                if (term < 0 && variable(term) == v)
                {
                    found = 1;
                    break;
                }
            }
        }
        if (!found)
        {
            return PMR89_EINVAL;
        }
    }
    return PMR89_OK;
}

struct matcher
{
    const pmr89_state *state;
    const pmr89_rule *rule;
    pmr89_term *binding;
    size_t *trail;
    size_t ntrail;
    size_t *remaining;
    pmr89_visit_fn visit;
    void *context;
};

static int unify(struct matcher *m, const pmr89_atom *pattern,
                 const pmr89_atom *fact)
{
    size_t j;
    size_t v;
    pmr89_term t;

    if (!same_shape(pattern, fact))
    {
        return 0;
    }
    for (j = 0; j < pattern->arity; ++j)
    {
        t = pattern->terms[j];
        if (t >= 0)
        {
            if (t != fact->terms[j])
            {
                return 0;
            }
        }
        else
        {
            v = (size_t)variable(t);
            if (m->binding[v] < 0)
            {
                m->binding[v] = fact->terms[j];
                m->trail[m->ntrail++] = v;
            }
            else if (m->binding[v] != fact->terms[j])
            {
                return 0;
            }
        }
    }
    return 1;
}

static pmr89_status search(struct matcher *m, size_t depth)
{
    pmr89_instance instance;
    pmr89_status status;
    size_t i;
    size_t mark;

    if (depth == m->rule->nlhs)
    {
        instance.rule = m->rule;
        instance.binding = m->binding;
        return m->visit(m->context, &instance);
    }
    for (i = 0; i < m->state->count; ++i)
    {
        if (m->remaining[i] == 0)
        {
            continue;
        }
        mark = m->ntrail;
        status = PMR89_OK;
        if (unify(m, &m->rule->lhs[depth], &m->state->facts[i].atom))
        {
            --m->remaining[i];
            status = search(m, depth + 1);
            ++m->remaining[i];
        }
        while (m->ntrail > mark)
        {
            m->binding[m->trail[--m->ntrail]] = -1;
        }
        if (status != PMR89_OK)
        {
            return status;
        }
    }
    return PMR89_OK;
}

pmr89_status pmr89_match(const pmr89_state *state, const pmr89_rule *rule,
                         pmr89_visit_fn visit, void *context)
{
    struct matcher m;
    pmr89_status status;
    void *p;
    size_t i;

    if (state == NULL || visit == NULL)
    {
        return PMR89_EINVAL;
    }
    status = rule_valid(rule);
    if (status != PMR89_OK)
    {
        return status;
    }
    m.state = state;
    m.rule = rule;
    m.visit = visit;
    m.context = context;
    m.ntrail = 0;
    status = allocate(rule->nvars, sizeof(*m.binding), &p);
    if (status != PMR89_OK)
    {
        return status;
    }
    m.binding = p;
    status = allocate(rule->nvars, sizeof(*m.trail), &p);
    if (status != PMR89_OK)
    {
        free(m.binding);
        return status;
    }
    m.trail = p;
    status = allocate(state->count, sizeof(*m.remaining), &p);
    if (status == PMR89_OK)
    {
        m.remaining = p;
        for (i = 0; i < rule->nvars; ++i)
        {
            m.binding[i] = -1;
        }
        for (i = 0; i < state->count; ++i)
        {
            m.remaining[i] = state->facts[i].count;
        }
        status = search(&m, 0);
        free(m.remaining);
    }
    free(m.trail);
    free(m.binding);
    return status;
}

static void compact(pmr89_state *state)
{
    size_t i;
    size_t n;

    n = 0;
    for (i = 0; i < state->count; ++i)
    {
        if (state->facts[i].count == 0)
        {
            free((void *)state->facts[i].atom.terms);
        }
        else
        {
            state->facts[n++] = state->facts[i];
        }
    }
    state->count = n;
}

pmr89_status pmr89_apply(const pmr89_state *state,
                         const pmr89_instance *instances, size_t count,
                         pmr89_state **out)
{
    pmr89_state *next;
    const pmr89_rule *rule;
    const pmr89_term *binding;
    pmr89_status status;
    size_t i;
    size_t j;
    size_t k;

    if (state == NULL || out == NULL || (count != 0 && instances == NULL))
    {
        return PMR89_EINVAL;
    }
    for (i = 0; i < count; ++i)
    {
        rule = instances[i].rule;
        binding = instances[i].binding;
        status = rule_valid(rule);
        if (status != PMR89_OK)
        {
            return status;
        }
        if (rule->nvars != 0 && binding == NULL)
        {
            return PMR89_EINVAL;
        }
        for (j = 0; j < rule->nvars; ++j)
        {
            if (binding[j] < 0)
            {
                return PMR89_EINVAL;
            }
        }
    }
    status = pmr89_state_new(state->facts, state->count, &next);
    if (status != PMR89_OK)
    {
        return status;
    }
    for (i = 0; i < count; ++i)
    {
        rule = instances[i].rule;
        for (j = 0; j < rule->nlhs; ++j)
        {
            k = lookup(next, &rule->lhs[j], instances[i].binding);
            if (k == next->count || next->facts == NULL ||
                next->facts[k].count == 0)
            {
                pmr89_state_free(next);
                return PMR89_CONFLICT;
            }
            --next->facts[k].count;
        }
    }
    for (i = 0; i < count; ++i)
    {
        rule = instances[i].rule;
        for (j = 0; j < rule->nrhs; ++j)
        {
            status = add(next, &rule->rhs[j], instances[i].binding, 1);
            if (status != PMR89_OK)
            {
                pmr89_state_free(next);
                return status;
            }
        }
    }
    compact(next);
    *out = next;
    return PMR89_OK;
}
