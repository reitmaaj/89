#ifndef CAT89_GAT_H
#define CAT89_GAT_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* Generalized algebraic signature, with dependent sorts and explicitly
     * supplied operation arguments. Variables use zero-based context levels.
     * Sort/operation references index the same ordered declaration array.
     * Every declaration may refer only to preceding declarations; contexts
     * may refer only to preceding variables.
     *
     * The structures are borrowed, finite, acyclic trees owned by the caller.
     * Type conversion uses structural equality after substitution, not
     * equality modulo the signature's equations. Explicit depth bounds guard
     * recursive traversal; zero permits no recursive operations.
     */
    typedef enum cat89_gat_term_kind
    {
        CAT89_GAT_VARIABLE = 0,
        CAT89_GAT_APPLICATION = 1
    } cat89_gat_term_kind;

    typedef struct cat89_gat_term
    {
        cat89_gat_term_kind kind;
        size_t index;
        size_t arity;
        const struct cat89_gat_term *const *args;
    } cat89_gat_term;

    typedef struct cat89_gat_type
    {
        size_t sort;
        size_t arity;
        const cat89_gat_term *const *args;
    } cat89_gat_type;

    typedef struct cat89_gat_context
    {
        size_t count;
        const cat89_gat_type *types;
    } cat89_gat_context;

    typedef enum cat89_gat_decl_kind
    {
        CAT89_GAT_SORT = 0,
        CAT89_GAT_OPERATION = 1
    } cat89_gat_decl_kind;

    typedef struct cat89_gat_decl
    {
        cat89_gat_decl_kind kind;
        cat89_gat_context parameters;
        /* Ignored for sort declarations. */
        cat89_gat_type result;
    } cat89_gat_decl;

    typedef struct cat89_gat_equation
    {
        cat89_gat_context context;
        const cat89_gat_term *left;
        const cat89_gat_term *right;
    } cat89_gat_equation;

    typedef struct cat89_gat_signature
    {
        size_t count;
        const cat89_gat_decl *declarations;
        size_t equations;
        const cat89_gat_equation *relations;
    } cat89_gat_signature;

    /* DOMAIN indicates an ill-typed expression; INVALID malformed syntax.
     * NOT_SUPPORTED indicates the depth bound prevented a conclusion.
     */
    cat89_status cat89_gat_validate(const cat89_gat_signature *signature,
                                    size_t depth);
    cat89_status cat89_gat_check(const cat89_gat_signature *signature,
                                 const cat89_gat_context *context,
                                 const cat89_gat_term *term,
                                 const cat89_gat_type *expected, size_t depth);

    /* Interpret a checked term in a model. Values are model-owned handles;
     * the callback receives borrowed argument handles and produces one
     * model-owned result valid for the duration of evaluation and caller use.
     * The caller supplies correctly typed valuation handles and a lawful
     * model interpretation. No claim of global model-law verification.
     */
    typedef cat89_status (*cat89_gat_apply)(void *ctx, size_t operation,
                                            const void *const *args,
                                            size_t arity, const void **out);

    cat89_status cat89_gat_evaluate(
        const cat89_gat_signature *signature, const cat89_gat_context *context,
        const cat89_gat_term *term, const cat89_gat_type *expected,
        const void *const *valuation, size_t count, cat89_gat_apply apply,
        void *ctx, size_t depth, const cat89_allocator *allocator,
        const void **out);

#ifdef __cplusplus
}
#endif

#endif
