#include <cat89/solver_z3.h>
#include <cat89/extension.h>
#include <limits.h>
#include <z3.h>

struct encoding
{
    Z3_context context;
    Z3_solver solver;
    Z3_sort integers;
    Z3_ast *variables;
};

static void ignore_error(Z3_context context, Z3_error_code code)
{
    (void)context;
    (void)code;
}

static int good(Z3_context context)
{
    return Z3_get_error_code(context) == Z3_OK;
}

static char *decimal(size_t n, char *s)
{
    *s = '\0';
    do
    {
        --s;
        *s = (char)('0' + n % 10);
        n /= 10;
    } while (n != 0);
    return s;
}

static Z3_ast numeral(struct encoding *e, size_t n)
{
    char buffer[sizeof(size_t) * CHAR_BIT + 1];
    char *s;

    s = decimal(n, buffer + sizeof(buffer) - 1);
    return Z3_mk_numeral(e->context, s, e->integers);
}

static cat89_status assert_formula(struct encoding *e, Z3_ast formula)
{
    if (formula == NULL || !good(e->context))
    {
        return CAT89_CALLBACK;
    }
    Z3_solver_assert(e->context, e->solver, formula);
    return good(e->context) ? CAT89_OK : CAT89_CALLBACK;
}

static cat89_status bounds(struct encoding *e,
                            const cat89_constraint_problem *p, size_t n)
{
    size_t i;
    size_t domain;
    Z3_ast zero;
    Z3_ast upper;
    Z3_symbol symbol;
    char name[sizeof(size_t) * CHAR_BIT + 1];
    cat89_status st;

    zero = numeral(e, 0);
    if (zero == NULL || !good(e->context))
    {
        return CAT89_CALLBACK;
    }
    for (i = 0; i < n; ++i)
    {
        st = cat89_constraint_domain(p, i, &domain);
        if (st != CAT89_OK)
        {
            return st;
        }
        symbol = Z3_mk_string_symbol(e->context,
                                     decimal(i, name + sizeof(name) - 1));
        if (!good(e->context))
        {
            return CAT89_CALLBACK;
        }
        e->variables[i] = Z3_mk_const(e->context, symbol, e->integers);
        if (e->variables[i] == NULL || !good(e->context))
        {
            return CAT89_CALLBACK;
        }
        st = assert_formula(e, Z3_mk_le(e->context, zero, e->variables[i]));
        if (st != CAT89_OK)
        {
            return st;
        }
        upper = numeral(e, domain);
        if (upper == NULL || !good(e->context))
        {
            return CAT89_CALLBACK;
        }
        st = assert_formula(e, Z3_mk_lt(e->context, e->variables[i], upper));
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    return CAT89_OK;
}

static Z3_ast combine(struct encoding *e, Z3_ast a, Z3_ast b, int and)
{
    Z3_ast args[2];

    if (a == NULL || b == NULL || !good(e->context))
    {
        return NULL;
    }
    args[0] = a;
    args[1] = b;
    return and ? Z3_mk_and(e->context, 2, args) :
                 Z3_mk_or(e->context, 2, args);
}

static Z3_ast row_formula(struct encoding *e,
                          const cat89_constraint_relation *r, size_t row)
{
    size_t i;
    Z3_ast value;
    Z3_ast eq;
    Z3_ast formula;

    formula = Z3_mk_true(e->context);
    if (formula == NULL || !good(e->context))
    {
        return NULL;
    }
    for (i = 0; i < r->arity; ++i)
    {
        value = numeral(e, r->values[row * r->arity + i]);
        if (value == NULL || !good(e->context))
        {
            return NULL;
        }
        eq = Z3_mk_eq(e->context, e->variables[r->variables[i]], value);
        formula = combine(e, formula, eq, 1);
        if (formula == NULL || !good(e->context))
        {
            return NULL;
        }
    }
    return formula;
}

static Z3_ast table_formula(struct encoding *e,
                            const cat89_constraint_relation *r)
{
    size_t row;
    Z3_ast formula;
    Z3_ast term;

    if (r->arity == 0)
    {
        return r->rows == 0 ? Z3_mk_false(e->context) :
                             Z3_mk_true(e->context);
    }
    formula = Z3_mk_false(e->context);
    if (formula == NULL || !good(e->context))
    {
        return NULL;
    }
    for (row = 0; row < r->rows; ++row)
    {
        term = row_formula(e, r, row);
        formula = combine(e, formula, term, 0);
        if (formula == NULL || !good(e->context))
        {
            return NULL;
        }
    }
    return formula;
}

static Z3_ast relation_formula(struct encoding *e,
                               const cat89_constraint_relation *r)
{
    Z3_ast formula;

    if (r->kind == CAT89_CONSTRAINT_TABLE)
    {
        return table_formula(e, r);
    }
    formula = Z3_mk_eq(e->context, e->variables[r->variables[0]],
                      e->variables[r->variables[1]]);
    if (formula == NULL || !good(e->context))
    {
        return NULL;
    }
    if (r->kind == CAT89_CONSTRAINT_UNEQUAL)
    {
        formula = Z3_mk_not(e->context, formula);
    }
    return formula;
}

static cat89_status relations(struct encoding *e,
                               const cat89_constraint_problem *p)
{
    size_t i;
    size_t n = cat89_constraint_relation_count(p);
    cat89_constraint_relation r;
    cat89_status st;

    for (i = 0; i < n; ++i)
    {
        st = cat89_constraint_relation_at(p, i, &r);
        if (st != CAT89_OK)
        {
            return st;
        }
        st = assert_formula(e, relation_formula(e, &r));
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    return CAT89_OK;
}

static cat89_status parse(const char *s, size_t *out)
{
    size_t value = 0;
    size_t digit;
    cat89_status st;

    if (s == NULL || *s == '\0')
    {
        return CAT89_CALLBACK;
    }
    for (; *s != '\0'; ++s)
    {
        if (*s < '0' || *s > '9')
        {
            return CAT89_CALLBACK;
        }
        digit = (size_t)(*s - '0');
        st = cat89_extension_size_mul(value, 10, &value);
        if (st == CAT89_OK)
        {
            st = cat89_extension_size_add(value, digit, &value);
        }
        if (st != CAT89_OK)
        {
            return CAT89_CALLBACK;
        }
    }
    *out = value;
    return CAT89_OK;
}

static cat89_status model_values(struct encoding *e, size_t *a, size_t n)
{
    Z3_model model;
    Z3_ast value;
    const char *s;
    size_t i;
    cat89_status st = CAT89_OK;

    model = Z3_solver_get_model(e->context, e->solver);
    if (model == NULL || !good(e->context))
    {
        return CAT89_CALLBACK;
    }
    Z3_model_inc_ref(e->context, model);
    for (i = 0; i < n; ++i)
    {
        value = NULL;
        if (!Z3_model_eval(e->context, model, e->variables[i], 1, &value) ||
            value == NULL || !good(e->context))
        {
            st = CAT89_CALLBACK;
            break;
        }
        s = Z3_get_numeral_string(e->context, value);
        if (!good(e->context))
        {
            st = CAT89_CALLBACK;
            break;
        }
        st = parse(s, &a[i]);
        if (st != CAT89_OK)
        {
            break;
        }
    }
    Z3_model_dec_ref(e->context, model);
    return st;
}

static cat89_status set_limit(struct encoding *e, Z3_params params,
                               const char *key, unsigned value)
{
    Z3_symbol name;

    if (value == 0)
    {
        return CAT89_OK;
    }
    name = Z3_mk_string_symbol(e->context, key);
    if (name == NULL || !good(e->context))
    {
        return CAT89_CALLBACK;
    }
    Z3_params_set_uint(e->context, params, name, value);
    return good(e->context) ? CAT89_OK : CAT89_CALLBACK;
}

static cat89_status configure(struct encoding *e,
                               const cat89_constraint_options *options)
{
    Z3_params params;
    cat89_status st;

    params = Z3_mk_params(e->context);
    if (params == NULL || !good(e->context))
    {
        return CAT89_CALLBACK;
    }
    Z3_params_inc_ref(e->context, params);
    st = set_limit(e, params, "rlimit", (unsigned)options->work_limit);
    if (st == CAT89_OK)
    {
        st = set_limit(e, params, "timeout", options->timeout_ms);
    }
    if (st == CAT89_OK)
    {
        Z3_solver_set_params(e->context, e->solver, params);
        if (!good(e->context))
        {
            st = CAT89_CALLBACK;
        }
    }
    Z3_params_dec_ref(e->context, params);
    return st;
}

static cat89_status solve(struct encoding *e,
                           const cat89_constraint_problem *p,
                           const cat89_constraint_options *options,
                           size_t *a, size_t n,
                           cat89_constraint_result *out)
{
    cat89_status st;
    Z3_lbool result;

    st = configure(e, options);
    if (st == CAT89_OK)
    {
        st = bounds(e, p, n);
    }
    if (st == CAT89_OK)
    {
        st = relations(e, p);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    result = Z3_solver_check(e->context, e->solver);
    if (!good(e->context))
    {
        return CAT89_CALLBACK;
    }
    if (result == Z3_L_FALSE)
    {
        *out = CAT89_CONSTRAINT_UNSAT;
    }
    else if (result == Z3_L_TRUE)
    {
        st = model_values(e, a, n);
        if (st == CAT89_OK)
        {
            *out = CAT89_CONSTRAINT_SAT;
        }
    }
    else if (result != Z3_L_UNDEF)
    {
        st = CAT89_CALLBACK;
    }
    return st;
}

cat89_status cat89_solver_z3_run(
    void *ctx, const cat89_constraint_problem *p,
    const cat89_constraint_options *options, size_t *a,
    cat89_constraint_result *out)
{
    struct encoding e;
    Z3_config config;
    size_t n;
    size_t bytes;
    cat89_status st;

    (void)ctx;
    if (out == NULL)
    {
        return CAT89_INVALID;
    }
    *out = CAT89_CONSTRAINT_UNKNOWN;
    if (p == NULL || options == NULL)
    {
        return CAT89_INVALID;
    }
    n = cat89_constraint_variable_count(p);
    if (n != 0 && a == NULL)
    {
        return CAT89_INVALID;
    }
    if (options->work_limit > (size_t)UINT_MAX)
    {
        return CAT89_NOT_SUPPORTED;
    }
    st = cat89_extension_size_mul(n, sizeof(Z3_ast), &bytes);
    if (st != CAT89_OK)
    {
        return st;
    }
    e.variables = cat89_extension_alloc(NULL, bytes);
    if (e.variables == NULL)
    {
        return CAT89_NOMEM;
    }
    config = Z3_mk_config();
    if (config == NULL)
    {
        cat89_extension_free(NULL, e.variables);
        return CAT89_CALLBACK;
    }
    e.context = Z3_mk_context(config);
    Z3_del_config(config);
    if (e.context == NULL)
    {
        cat89_extension_free(NULL, e.variables);
        return CAT89_CALLBACK;
    }
    Z3_set_error_handler(e.context, ignore_error);
    e.solver = Z3_mk_solver(e.context);
    st = CAT89_CALLBACK;
    if (e.solver != NULL && good(e.context))
    {
        Z3_solver_inc_ref(e.context, e.solver);
        e.integers = Z3_mk_int_sort(e.context);
        if (e.integers != NULL && good(e.context))
        {
            st = solve(&e, p, options, a, n, out);
        }
        Z3_solver_dec_ref(e.context, e.solver);
    }
    Z3_del_context(e.context);
    cat89_extension_free(NULL, e.variables);
    return st;
}
