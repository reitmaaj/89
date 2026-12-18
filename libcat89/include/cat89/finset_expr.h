#ifndef CAT89_FINSET_EXPR_H
#define CAT89_FINSET_EXPR_H

#include <cat89.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* A finite nominal type is an index in the cardinality vector, not its
     * cardinality. A typed column has one value per input row. A table is a
     * total finite function on the row-major product of its argument types.
     * Descriptors and data are borrowed for the duration of evaluation.
     */
    typedef struct cat89_expr_column
    {
        size_t type;
        const size_t *values;
        size_t length;
    } cat89_expr_column;

    typedef struct cat89_expr_table
    {
        size_t type;
        const size_t *args;
        size_t arity;
        const size_t *values;
        size_t length;
    } cat89_expr_table;

    typedef enum cat89_expr_op
    {
        CAT89_EXPR_CONST = 0,
        CAT89_EXPR_INPUT,
        CAT89_EXPR_LOOKUP,
        CAT89_EXPR_EQ,
        CAT89_EXPR_NOT,
        CAT89_EXPR_AND,
        CAT89_EXPR_OR,
        CAT89_EXPR_IF
    } cat89_expr_op;

    /* Topologically ordered DAG; operands are indices of earlier nodes.
     * first/count address a slice of the operand array.
     * argument identifies a constant ordinal, input column, or table.
     * For other operators argument is ignored. The last node is the result.
     */
    typedef struct cat89_expr_node
    {
        cat89_expr_op op;
        size_t type;
        size_t first;
        size_t count;
        size_t argument;
    } cat89_expr_node;

    /* Check types, topology, arities and table shapes before evaluation.
     * Values encountered during evaluation must be in their declared domains.
     * Boolean type must have cardinality two. All nodes evaluate eagerly.
     * Output is unchanged on failure, including allocation failure.
     * No global state, callbacks or solver dependencies.
     */
    cat89_status cat89_finset_expr_eval(
        const size_t *domains, size_t type_count, size_t bool_type,
        const cat89_expr_node *nodes, size_t node_count, const size_t *operands,
        size_t operand_count, const cat89_expr_column *columns,
        size_t column_count, const cat89_expr_table *tables, size_t table_count,
        size_t rows, size_t *out, const cat89_allocator *allocator);

    /* Quantify a row-major Boolean matrix of rows x width.
     * universal=0: exists; universal=1: forall. Empty fibres have the
     * standard false/true values. Validate before writing any output.
     */
    cat89_status cat89_finset_expr_reduce(const size_t *values, size_t length,
                                          size_t rows, size_t width,
                                          int universal, size_t *out);

#ifdef __cplusplus
}
#endif

#endif
