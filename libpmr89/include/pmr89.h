#ifndef PMR89_H
#define PMR89_H

#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum pmr89_status
    {
        PMR89_OK = 0,
        PMR89_END = 1,
        PMR89_CONFLICT = 4,
        PMR89_EINVAL = -1,
        PMR89_ENOMEM = -2,
        PMR89_EINTERNAL = -7,
        PMR89_EOVERFLOW = -8,
        PMR89_EUTF8 = -9,
        PMR89_ESYNTAX = -10,
        PMR89_ERULE = -11
    } pmr89_status;

    /* Nonnegative terms are constants; -1, -2, ... denote variables 0, 1, ... .
     */
    typedef long pmr89_term;

    typedef struct pmr89_atom
    {
        unsigned long predicate;
        size_t arity;
        const pmr89_term *terms;
    } pmr89_atom;

    typedef struct pmr89_fact
    {
        pmr89_atom atom;
        size_t count;
    } pmr89_fact;

    typedef struct pmr89_rule
    {
        size_t nvars;
        const pmr89_atom *lhs;
        size_t nlhs;
        const pmr89_atom *rhs;
        size_t nrhs;
    } pmr89_rule;

    typedef struct pmr89_instance
    {
        const pmr89_rule *rule;
        const pmr89_term *binding; /* rule->nvars ground terms */
    } pmr89_instance;

    typedef struct pmr89_state pmr89_state;

    /* The instance and binding are borrowed for the callback duration only.
     * Return OK to continue, END to stop, or another status to propagate.
     */
    typedef pmr89_status (*pmr89_visit_fn)(void *context,
                                           const pmr89_instance *instance);

    /* Copy and coalesce ground facts. Zero counts are ignored.
     * On non-OK, *out remains unchanged. Destroy a successful result with
     * pmr89_state_free.
     */
    pmr89_status pmr89_state_new(const pmr89_fact *facts, size_t count,
                                 pmr89_state **out);
    void pmr89_state_free(pmr89_state *state);

    /* Read-only view borrowed until state destruction; state must be nonnull.
     * The result may be NULL for an empty state. count must be nonnull.
     */
    const pmr89_fact *pmr89_state_facts(const pmr89_state *state,
                                        size_t *count);

    /* Enumerate each enabled substitution once. Exhaustion returns OK;
     * callback termination returns END. All variables must occur in the LHS.
     */
    pmr89_status pmr89_match(const pmr89_state *state, const pmr89_rule *rule,
                             pmr89_visit_fn visit, void *context);

    /* Apply a simultaneous batch against the original state. No produced token
     * can satisfy a consumption in the same batch. Return CONFLICT if
     * insufficient. On success, *out owns a new state. Otherwise *out remains
     * unchanged.
     */
    pmr89_status pmr89_apply(const pmr89_state *state,
                             const pmr89_instance *instances, size_t count,
                             pmr89_state **out);

#ifdef __cplusplus
}
#endif

#endif
