#include <cat89/solver_highs.h>
#include <interfaces/highs_c_api.h>

#include <float.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* Conservative portable limit, also valid for 64-bit HighsInt builds. */
static int fits(size_t n)
{
    return n <= (size_t)INT_MAX;
}

typedef struct model
{
    HighsInt cols;
    HighsInt rows;
    HighsInt nz;
    HighsInt *start;
    HighsInt *index;
    HighsInt *integer;
    double *value;
    double *cost;
    double *cl;
    double *cu;
    double *rl;
    double *ru;
    int mip;
    double *quadratic;
    HighsInt qnz;
} model;

static void clear_model(model *m)
{
    free(m->start);
    free(m->index);
    free(m->integer);
    free(m->value);
    free(m->cost);
    free(m->cl);
    free(m->cu);
    free(m->rl);
    free(m->ru);
    free(m->quadratic);
}

static void *array(size_t n, size_t width)
{
    if (n == 0)
    {
        n = 1;
    }
    if (n > (size_t)-1 / width)
    {
        return NULL;
    }
    return calloc(n, width);
}

static cat89_status allocate_model(model *m, size_t nc, size_t nr, size_t nz)
{
    if (!fits(nc) || !fits(nr) || !fits(nz))
    {
        return CAT89_NOT_SUPPORTED;
    }
    m->cols = (HighsInt)nc;
    m->rows = (HighsInt)nr;
    m->nz = (HighsInt)nz;
    m->start = array(nr + 1, sizeof(*m->start));
    m->index = array(nz, sizeof(*m->index));
    m->integer = array(nc, sizeof(*m->integer));
    m->value = array(nz, sizeof(*m->value));
    m->cost = array(nc, sizeof(*m->cost));
    m->cl = array(nc, sizeof(*m->cl));
    m->cu = array(nc, sizeof(*m->cu));
    m->rl = array(nr, sizeof(*m->rl));
    m->ru = array(nr, sizeof(*m->ru));
    m->quadratic = array(nc, sizeof(*m->quadratic));
    if (!m->start || !m->index || !m->integer || !m->value || !m->cost ||
        !m->cl || !m->cu || !m->rl || !m->ru || !m->quadratic)
    {
        return CAT89_NOMEM;
    }
    return CAT89_OK;
}

/* Refuse finite bounds that the provider would interpret as infinite. */
static int represent_bounds(cat89_opt_bounds b, double inf, double *lo,
                            double *hi)
{
    if ((b.has_lower && (b.lower <= -inf || b.lower >= inf)) ||
        (b.has_upper && (b.upper <= -inf || b.upper >= inf)))
    {
        return 0;
    }
    *lo = b.has_lower ? b.lower : -inf;
    *hi = b.has_upper ? b.upper : inf;
    return 1;
}

static cat89_status fill_model(model *m, const cat89_opt_problem *p, double inf,
                               double small, double large, double infinite_cost)
{
    cat89_opt_variable v;
    cat89_opt_row r;
    size_t i;
    size_t j;
    size_t nz = 0;
    double a;
    for (i = 0; i < (size_t)m->cols; ++i)
    {
        if (cat89_opt_variable_at(p, i, &v) != CAT89_OK ||
            !represent_bounds(v.bounds, inf, &m->cl[i], &m->cu[i]) ||
            v.cost <= -infinite_cost || v.cost >= infinite_cost)
        {
            return CAT89_NOT_SUPPORTED;
        }
        m->integer[i] =
            v.integral ? kHighsVarTypeInteger : kHighsVarTypeContinuous;
        m->mip |= v.integral;
        m->cost[i] = v.cost;
        if (cat89_opt_quadratic_at(p, i, &m->quadratic[i]) != CAT89_OK)
        {
            return CAT89_CALLBACK;
        }
        a = m->quadratic[i] < 0.0 ? -m->quadratic[i] : m->quadratic[i];
        if (a != 0.0)
        {
            if (a <= small || a >= large)
            {
                return CAT89_NOT_SUPPORTED;
            }
            ++m->qnz;
        }
    }
    for (i = 0; i < (size_t)m->rows; ++i)
    {
        if (cat89_opt_row_at(p, i, &r) != CAT89_OK ||
            !represent_bounds(r.bounds, inf, &m->rl[i], &m->ru[i]))
        {
            return CAT89_NOT_SUPPORTED;
        }
        m->start[i] = (HighsInt)nz;
        for (j = 0; j < r.count; ++j)
        {
            a = r.values[j] < 0.0 ? -r.values[j] : r.values[j];
            if (a <= small || a >= large)
            {
                return CAT89_NOT_SUPPORTED;
            }
            m->index[nz] = (HighsInt)r.columns[j];
            m->value[nz++] = r.values[j];
        }
    }
    m->start[m->rows] = (HighsInt)nz;
    return m->mip && m->qnz ? CAT89_NOT_SUPPORTED : CAT89_OK;
}

static cat89_status prepare(model *m, const cat89_opt_problem *p, void *h)
{
    size_t nr = cat89_opt_row_count(p);
    size_t nz = 0;
    size_t i;
    cat89_opt_row r;
    cat89_status s;
    double inf;
    double small;
    double large;
    double cost;
    for (i = 0; i < nr; ++i)
    {
        s = cat89_opt_row_at(p, i, &r);
        if (s != CAT89_OK)
        {
            return s;
        }
        if (!fits(r.count) || nz > (size_t)INT_MAX - r.count)
        {
            return CAT89_NOT_SUPPORTED;
        }
        nz += r.count;
    }
    s = allocate_model(m, cat89_opt_variable_count(p), nr, nz);
    if (s != CAT89_OK)
    {
        return s;
    }
    if (Highs_getDoubleOptionValue(h, "infinite_bound", &inf) !=
            kHighsStatusOk ||
        Highs_getDoubleOptionValue(h, "small_matrix_value", &small) !=
            kHighsStatusOk ||
        Highs_getDoubleOptionValue(h, "large_matrix_value", &large) !=
            kHighsStatusOk ||
        Highs_getDoubleOptionValue(h, "infinite_cost", &cost) != kHighsStatusOk)
    {
        return CAT89_CALLBACK;
    }
    return fill_model(m, p, inf, small, large, cost);
}

static cat89_status configure(void *h, const cat89_opt_options *o, int mip)
{
    if (Highs_setBoolOptionValue(h, "output_flag", 0) != kHighsStatusOk)
    {
        return CAT89_CALLBACK;
    }
    if (Highs_setDoubleOptionValue(h, "primal_feasibility_tolerance",
                                   o->tolerance) != kHighsStatusOk ||
        (mip && Highs_setDoubleOptionValue(h, "mip_feasibility_tolerance",
                                           o->tolerance) != kHighsStatusOk) ||
        (mip && Highs_setDoubleOptionValue(h, "mip_rel_gap", o->relative_gap) !=
                    kHighsStatusOk) ||
        (mip &&
         Highs_setDoubleOptionValue(h, "mip_abs_gap", 0.0) != kHighsStatusOk) ||
        (Highs_setDoubleOptionValue(
             h, "time_limit",
             o->time_limit_ms ? (double)o->time_limit_ms / 1000.0
                              : Highs_getInfinity(h)) != kHighsStatusOk))
    {
        return CAT89_NOT_SUPPORTED;
    }
    return CAT89_OK;
}

static cat89_status submit_hessian(void *h, const model *m)
{
    HighsInt *start;
    HighsInt *index;
    double *value;
    HighsInt i;
    HighsInt k = 0;
    HighsInt rc;
    if (!m->qnz)
    {
        return CAT89_OK;
    }
    start = array((size_t)m->cols + 1, sizeof(*start));
    index = array((size_t)m->qnz, sizeof(*index));
    value = array((size_t)m->qnz, sizeof(*value));
    if (!start || !index || !value)
    {
        free(start);
        free(index);
        free(value);
        return CAT89_NOMEM;
    }
    for (i = 0; i < m->cols; ++i)
    {
        start[i] = k;
        if (m->quadratic[i] != 0.0)
        {
            index[k] = i;
            value[k++] = m->quadratic[i];
        }
    }
    start[m->cols] = k;
    rc = Highs_passHessian(h, m->cols, m->qnz, kHighsHessianFormatTriangular,
                           start, index, value);
    free(start);
    free(index);
    free(value);
    return rc == kHighsStatusOk ? CAT89_OK : CAT89_CALLBACK;
}

static cat89_status submit(void *h, const model *m, const cat89_opt_problem *p)
{
    cat89_opt_sense sense;
    double offset;
    HighsInt hs;
    HighsInt rc;
    cat89_status s = cat89_opt_objective(p, &sense, &offset);
    if (s != CAT89_OK)
    {
        return s;
    }
    hs = sense == CAT89_OPT_MINIMIZE ? kHighsObjSenseMinimize
                                     : kHighsObjSenseMaximize;
    if (m->mip)
    {
        rc =
            Highs_passMip(h, m->cols, m->rows, m->nz, kHighsMatrixFormatRowwise,
                          hs, offset, m->cost, m->cl, m->cu, m->rl, m->ru,
                          m->start, m->index, m->value, m->integer);
    }
    else
    {
        rc = Highs_passLp(h, m->cols, m->rows, m->nz, kHighsMatrixFormatRowwise,
                          hs, offset, m->cost, m->cl, m->cu, m->rl, m->ru,
                          m->start, m->index, m->value);
    }
    return rc == kHighsStatusOk ? submit_hessian(h, m) : CAT89_CALLBACK;
}

static cat89_status extract(void *h, double *x, cat89_opt_result *result)
{
    HighsInt status = Highs_getModelStatus(h);
    HighsInt primal;
    if (status == kHighsModelStatusLoadError ||
        status == kHighsModelStatusModelError ||
        status == kHighsModelStatusPresolveError ||
        status == kHighsModelStatusSolveError ||
        status == kHighsModelStatusPostsolveError)
    {
        return CAT89_CALLBACK;
    }
    if (status == kHighsModelStatusInfeasible)
    {
        *result = CAT89_OPT_INFEASIBLE;
    }
    else if (status == kHighsModelStatusUnbounded)
    {
        *result = CAT89_OPT_UNBOUNDED;
    }
    else if (status == kHighsModelStatusUnboundedOrInfeasible)
    {
        *result = CAT89_OPT_INFEASIBLE_OR_UNBOUNDED;
    }
    else if (Highs_getIntInfoValue(h, "primal_solution_status", &primal) ==
                 kHighsStatusOk &&
             primal == kHighsSolutionStatusFeasible)
    {
        if (Highs_getSolution(h, x, NULL, NULL, NULL) != kHighsStatusOk)
        {
            return CAT89_CALLBACK;
        }
        *result = status == kHighsModelStatusOptimal ? CAT89_OPT_OPTIMAL
                                                     : CAT89_OPT_FEASIBLE;
    }
    else if (status == kHighsModelStatusOptimal)
    {
        return CAT89_CALLBACK;
    }
    return CAT89_OK;
}

typedef struct request
{
    const double *start;
    double *column_dual;
    double *row_dual;
    cat89_solver_highs_info info;
} request;

static int finite_number(double x)
{
    return x >= -DBL_MAX && x <= DBL_MAX;
}

static int finite_array(const double *x, size_t n)
{
    size_t i;
    for (i = 0; x && i < n; ++i)
    {
        if (!finite_number(x[i]))
        {
            return 0;
        }
    }
    return 1;
}

static cat89_status diagnostics(void *h, const model *m, request *r,
                                cat89_opt_result result)
{
    HighsInt dual;
    double bound;
    double gap;
    if (!r)
    {
        return CAT89_OK;
    }
    r->info.time_limit = Highs_getModelStatus(h) == kHighsModelStatusTimeLimit;
    if (m->mip && (result == CAT89_OPT_FEASIBLE || result == CAT89_OPT_OPTIMAL))
    {
        if (Highs_getDoubleInfoValue(h, "mip_dual_bound", &bound) ==
                kHighsStatusOk &&
            finite_number(bound))
        {
            r->info.has_bound = 1;
            r->info.bound = bound;
        }
        if (Highs_getDoubleInfoValue(h, "mip_gap", &gap) == kHighsStatusOk &&
            finite_number(gap) && gap >= 0.0)
        {
            r->info.has_gap = 1;
            r->info.relative_gap = gap;
        }
    }
    if (!m->mip && result == CAT89_OPT_OPTIMAL &&
        Highs_getIntInfoValue(h, "dual_solution_status", &dual) ==
            kHighsStatusOk &&
        dual == kHighsSolutionStatusFeasible)
    {
        if ((r->column_dual || r->row_dual) &&
            (Highs_getSolution(h, NULL, r->column_dual, NULL, r->row_dual) !=
                 kHighsStatusOk ||
             !finite_array(r->column_dual, (size_t)m->cols) ||
             !finite_array(r->row_dual, (size_t)m->rows)))
        {
            return CAT89_CALLBACK;
        }
        r->info.has_dual = 1;
    }
    return CAT89_OK;
}

static cat89_status run(void *ctx, const cat89_opt_problem *p,
                        const cat89_opt_options *o, double *x,
                        cat89_opt_result *result)
{
    request *r = ctx;
    model m = {0};
    cat89_status s;
    void *h;
    double objective;
    int valid;
    if (!result)
    {
        return CAT89_INVALID;
    }
    *result = CAT89_OPT_UNKNOWN;
    if (!p || !o || (cat89_opt_variable_count(p) && !x))
    {
        return CAT89_INVALID;
    }
    /* HiGHS reports an empty model separately; handle zero columns exactly. */
    if (!cat89_opt_variable_count(p))
    {
        s = cat89_opt_validate(p, NULL, 0, o->tolerance, &valid, &objective);
        if (s == CAT89_OK)
        {
            *result = valid ? CAT89_OPT_OPTIMAL : CAT89_OPT_INFEASIBLE;
        }
        return s;
    }
    h = Highs_create();
    if (!h)
    {
        return CAT89_NOMEM;
    }
    s = prepare(&m, p, h);
    if (s == CAT89_OK)
    {
        s = configure(h, o, m.mip);
    }
    if (s == CAT89_OK)
    {
        s = submit(h, &m, p);
    }
    if (s == CAT89_OK && r && r->start &&
        Highs_setSolution(h, r->start, NULL, NULL, NULL) != kHighsStatusOk)
    {
        s = CAT89_CALLBACK;
    }
    if (s == CAT89_OK)
    {
        if (Highs_run(h) == kHighsStatusError)
        {
            s = CAT89_CALLBACK;
        }
        else
        {
            s = extract(h, x, result);
            if (s == CAT89_OK)
            {
                s = diagnostics(h, &m, r, *result);
            }
        }
    }
    clear_model(&m);
    Highs_destroy(h);
    return s;
}

cat89_status cat89_solver_highs_run(void *ctx, const cat89_opt_problem *p,
                                    const cat89_opt_options *o, double *x,
                                    cat89_opt_result *result)
{
    if (ctx)
    {
        if (result)
        {
            *result = CAT89_OPT_UNKNOWN;
        }
        return CAT89_INVALID;
    }
    return run(NULL, p, o, x, result);
}

static int matching_buffer(const void *p, size_t n, size_t expected)
{
    return p ? n == expected : n == 0;
}

cat89_status cat89_solver_highs_solve(
    const cat89_opt_problem *p, const cat89_opt_options *options,
    const double *start, size_t start_count, double *x, size_t count,
    cat89_opt_result *result, double *objective, double *column_dual,
    size_t column_count, double *row_dual, size_t row_count,
    cat89_solver_highs_info *info)
{
    const cat89_solver_highs_info empty = {0};
    request r = {0};
    cat89_status s;
    double value;
    int valid;
    if (result)
    {
        *result = CAT89_OPT_UNKNOWN;
    }
    if (!info)
    {
        return CAT89_INVALID;
    }
    *info = empty;
    if (!p || !result || !objective ||
        !matching_buffer(start, start_count, cat89_opt_variable_count(p)) ||
        !matching_buffer(column_dual, column_count,
                         cat89_opt_variable_count(p)) ||
        !matching_buffer(row_dual, row_count, cat89_opt_row_count(p)))
    {
        return CAT89_INVALID;
    }
    if (start)
    {
        s = cat89_opt_validate(p, start, start_count,
                               options ? options->tolerance : 1e-6, &valid,
                               &value);
        if (s != CAT89_OK)
        {
            return s;
        }
        if (!valid)
        {
            return CAT89_DOMAIN;
        }
    }
    r.start = start;
    if (column_dual)
    {
        r.column_dual = array(column_count, sizeof(double));
    }
    if (row_dual)
    {
        r.row_dual = array(row_count, sizeof(double));
    }
    if ((column_dual && !r.column_dual) || (row_dual && !r.row_dual))
    {
        s = CAT89_NOMEM;
    }
    else
    {
        s = cat89_opt_solve(p, run, &r, options, x, count, result, objective);
    }
    if (s == CAT89_OK)
    {
        if (r.info.has_dual && column_dual)
        {
            memcpy(column_dual, r.column_dual, column_count * sizeof(double));
        }
        if (r.info.has_dual && row_dual)
        {
            memcpy(row_dual, r.row_dual, row_count * sizeof(double));
        }
        *info = r.info;
    }
    free(r.column_dual);
    free(r.row_dual);
    return s;
}

struct cat89_solver_highs_session
{
    void *highs;
    model loaded;
    cat89_opt_sense sense;
    double offset;
};

cat89_status cat89_solver_highs_session_new(cat89_solver_highs_session **out)
{
    if (!out)
    {
        return CAT89_INVALID;
    }
    *out = calloc(1, sizeof(**out));
    return *out ? CAT89_OK : CAT89_NOMEM;
}

void cat89_solver_highs_session_reset(cat89_solver_highs_session *s)
{
    const model empty = {0};
    if (s)
    {
        if (s->highs)
        {
            Highs_destroy(s->highs);
        }
        s->highs = NULL;
        clear_model(&s->loaded);
        s->loaded = empty;
    }
}

void cat89_solver_highs_session_release(cat89_solver_highs_session *s)
{
    cat89_solver_highs_session_reset(s);
    free(s);
}

static int same_structure(const model *a, const model *b)
{
    HighsInt i;
    if (a->cols != b->cols || a->rows != b->rows || a->nz != b->nz ||
        a->mip != b->mip || a->qnz != b->qnz)
    {
        return 0;
    }
    for (i = 0; i < a->rows; ++i)
    {
        if (a->start[i] != b->start[i])
        {
            return 0;
        }
    }
    for (i = 0; i < a->nz; ++i)
    {
        if (a->index[i] != b->index[i] || a->value[i] != b->value[i])
        {
            return 0;
        }
    }
    for (i = 0; i < a->cols; ++i)
    {
        if (a->integer[i] != b->integer[i] ||
            a->quadratic[i] != b->quadratic[i])
        {
            return 0;
        }
    }
    return 1;
}

static cat89_status update_parameters(void *h, const model *old,
                                      const model *next, double old_offset,
                                      double next_offset)
{
    HighsInt i;
    for (i = 0; i < old->cols; ++i)
    {
        if (old->cost[i] != next->cost[i] &&
            Highs_changeColCost(h, i, next->cost[i]) != kHighsStatusOk)
        {
            return CAT89_CALLBACK;
        }
        if ((old->cl[i] != next->cl[i] || old->cu[i] != next->cu[i]) &&
            Highs_changeColBounds(h, i, next->cl[i], next->cu[i]) !=
                kHighsStatusOk)
        {
            return CAT89_CALLBACK;
        }
    }
    for (i = 0; i < old->rows; ++i)
    {
        if ((old->rl[i] != next->rl[i] || old->ru[i] != next->ru[i]) &&
            Highs_changeRowBounds(h, i, next->rl[i], next->ru[i]) !=
                kHighsStatusOk)
        {
            return CAT89_CALLBACK;
        }
    }
    if (old_offset != next_offset &&
        Highs_changeObjectiveOffset(h, next_offset) != kHighsStatusOk)
    {
        return CAT89_CALLBACK;
    }
    return CAT89_OK;
}

static cat89_status session_load(cat89_solver_highs_session *s,
                                 const cat89_opt_problem *p,
                                 const cat89_opt_options *o, model *next)
{
    cat89_status st;
    cat89_opt_sense sense;
    double offset;
    int fresh = s->highs == NULL;
    if (fresh)
    {
        s->highs = Highs_create();
        if (!s->highs)
        {
            return CAT89_NOMEM;
        }
    }
    st = prepare(next, p, s->highs);
    if (st == CAT89_OK)
    {
        st = cat89_opt_objective(p, &sense, &offset);
    }
    if (st == CAT89_OK && !fresh &&
        (s->sense != sense || !same_structure(&s->loaded, next)))
    {
        return CAT89_DOMAIN;
    }
    if (st == CAT89_OK)
    {
        st = configure(s->highs, o, next->mip);
    }
    if (st == CAT89_OK)
    {
        st = fresh ? submit(s->highs, next, p)
                   : update_parameters(s->highs, &s->loaded, next, s->offset,
                                       offset);
    }
    if (st != CAT89_OK)
    {
        cat89_solver_highs_session_reset(s);
        return st;
    }
    s->sense = sense;
    s->offset = offset;
    return CAT89_OK;
}

cat89_status cat89_solver_highs_session_run(void *ctx,
                                            const cat89_opt_problem *p,
                                            const cat89_opt_options *o,
                                            double *x, cat89_opt_result *result)
{
    cat89_solver_highs_session *s = ctx;
    const model empty = {0};
    model next = {0};
    cat89_status st;
    if (!result)
    {
        return CAT89_INVALID;
    }
    *result = CAT89_OPT_UNKNOWN;
    if (!s || !p || !o || (cat89_opt_variable_count(p) && !x))
    {
        return CAT89_INVALID;
    }
    if (!cat89_opt_variable_count(p))
    {
        return s->highs ? CAT89_DOMAIN : run(NULL, p, o, x, result);
    }
    st = session_load(s, p, o, &next);
    if (st == CAT89_OK)
    {
        clear_model(&s->loaded);
        s->loaded = next;
        next = empty;
        if (Highs_run(s->highs) == kHighsStatusError)
        {
            st = CAT89_CALLBACK;
        }
        else
        {
            st = extract(s->highs, x, result);
        }
        if (st != CAT89_OK)
        {
            cat89_solver_highs_session_reset(s);
            *result = CAT89_OPT_UNKNOWN;
        }
    }
    clear_model(&next);
    return st;
}
