#include <cat89/finset_expr.h>
#include <test.h>

int cat89_test_failures = 0;

static void test_eval(void)
{
    size_t domains[] = {2, 3, 3};
    size_t input[] = {0, 1, 2, 1};
    size_t table_args[] = {1};
    size_t table_values[] = {2, 0, 1};
    size_t operands[] = {0, 1, 2, 3, 4, 3, 4, 5, 6, 2, 1};
    cat89_expr_node nodes[] = {
        {CAT89_EXPR_INPUT, 1, 0, 0, 0},
        {CAT89_EXPR_LOOKUP, 1, 0, 1, 0},
        {CAT89_EXPR_CONST, 1, 0, 0, 0},
        {CAT89_EXPR_EQ, 0, 1, 2, 0},
        {CAT89_EXPR_NOT, 0, 3, 1, 0},
        {CAT89_EXPR_AND, 0, 4, 2, 0},
        {CAT89_EXPR_OR, 0, 6, 2, 0},
        {CAT89_EXPR_IF, 1, 8, 3, 0}
    };
    cat89_expr_column column;
    cat89_expr_table table;
    size_t output[] = {99, 99, 99, 99};

    column.type = 1;
    column.values = input;
    column.length = 4;
    table.type = 1;
    table.args = table_args;
    table.arity = 1;
    table.values = table_values;
    table.length = 3;
    /* Node 5 is not-eq AND eq; node 6 is not-eq OR node 5.
     * IF(not-eq, zero, lookup) yields zero everywhere. */
    T_STATUS(cat89_finset_expr_eval(domains, 3, 0, nodes, 8, operands,
                                    11, &column, 1, &table, 1, 4,
                                    output, NULL), CAT89_OK);
    T_EQ_UL(output[0], 0);
    T_EQ_UL(output[1], 0);
    T_EQ_UL(output[2], 0);
    T_EQ_UL(output[3], 0);

    /* A nominally distinct type of equal cardinality cannot compare. */
    nodes[2].type = 2;
    output[0] = 99;
    T_STATUS(cat89_finset_expr_eval(domains, 3, 0, nodes, 8, operands,
                                    11, &column, 1, &table, 1, 4,
                                    output, NULL), CAT89_DOMAIN);
    T_EQ_UL(output[0], 99);
    nodes[2].type = 1;
    input[3] = 3;
    T_STATUS(cat89_finset_expr_eval(domains, 3, 0, nodes, 8, operands,
                                    11, &column, 1, &table, 1, 4,
                                    output, NULL), CAT89_DOMAIN);
    T_EQ_UL(output[0], 99);
    input[3] = 1;
    table_values[2] = 3;
    T_STATUS(cat89_finset_expr_eval(domains, 3, 0, nodes, 8, operands,
                                    11, &column, 1, &table, 1, 4,
                                    output, NULL), CAT89_DOMAIN);
    table_values[2] = 1;
    operands[0] = 1;
    T_STATUS(cat89_finset_expr_eval(domains, 3, 0, nodes, 8, operands,
                                    11, &column, 1, &table, 1, 4,
                                    output, NULL), CAT89_INVALID);
    operands[0] = 0;
    column.length = 0;
    T_STATUS(cat89_finset_expr_eval(domains, 3, 0, nodes, 8, operands,
                                    11, &column, 1, &table, 1, 0,
                                    NULL, NULL), CAT89_OK);
}

static void test_quantifiers(void)
{
    size_t values[] = {0, 1, 0, 0, 1, 1};
    size_t output[] = {99, 99, 99};

    T_STATUS(cat89_finset_expr_reduce(values, 6, 3, 2, 0, output),
             CAT89_OK);
    T_EQ_UL(output[0], 1);
    T_EQ_UL(output[1], 0);
    T_EQ_UL(output[2], 1);
    T_STATUS(cat89_finset_expr_reduce(values, 6, 3, 2, 1, output),
             CAT89_OK);
    T_EQ_UL(output[0], 0);
    T_EQ_UL(output[1], 0);
    T_EQ_UL(output[2], 1);
    T_STATUS(cat89_finset_expr_reduce(NULL, 0, 3, 0, 1, output),
             CAT89_OK);
    T_EQ_UL(output[0], 1);
    T_EQ_UL(output[2], 1);
    T_STATUS(cat89_finset_expr_reduce(NULL, 0, 3, 0, 0, output),
             CAT89_OK);
    T_EQ_UL(output[0], 0);
    T_EQ_UL(output[2], 0);
    values[5] = 2;
    output[0] = 99;
    T_STATUS(cat89_finset_expr_reduce(values, 6, 3, 2, 1, output),
             CAT89_DOMAIN);
    T_EQ_UL(output[0], 99);
}

int main(void)
{
    T_START();
    test_eval();
    test_quantifiers();
    return T_END() ? 0 : 1;
}
