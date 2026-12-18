#include <cat89/finset_expr.h>
#include <cat89/extension.h>

#include <string.h>

static int is_bool(const cat89_expr_node *nodes, const size_t *args,
                   size_t count, size_t bool_type)
{
    size_t i;

    for (i = 0; i < count; ++i)
    {
        if (nodes[args[i]].type != bool_type)
        {
            return 0;
        }
    }
    return 1;
}

static cat89_status table_shape(const cat89_expr_table *table,
                                const size_t *domains, size_t type_count)
{
    size_t i;
    size_t length = 1;
    cat89_status st;

    if (table->type >= type_count ||
        (table->arity != 0 && table->args == NULL) ||
        (table->length != 0 && table->values == NULL))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < table->arity; ++i)
    {
        if (table->args[i] >= type_count)
        {
            return CAT89_INVALID;
        }
        st = cat89_extension_size_mul(length, domains[table->args[i]],
                                      &length);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    return length == table->length ? CAT89_OK : CAT89_DOMAIN;
}

static cat89_status check_node(
    const cat89_expr_node *nodes, size_t index, const size_t *args,
    const size_t *domains, size_t bool_type,
    const cat89_expr_column *columns, size_t column_count,
    const cat89_expr_table *tables, size_t table_count)
{
    const cat89_expr_node *node = &nodes[index];
    const cat89_expr_table *table;
    size_t i;

    switch (node->op)
    {
        case CAT89_EXPR_CONST:
            return node->count == 0 &&
                   node->argument < domains[node->type] ?
                   CAT89_OK : CAT89_DOMAIN;
        case CAT89_EXPR_INPUT:
            return node->count == 0 && node->argument < column_count &&
                   columns[node->argument].type == node->type ?
                   CAT89_OK : CAT89_DOMAIN;
        case CAT89_EXPR_LOOKUP:
            if (node->argument >= table_count)
            {
                return CAT89_INVALID;
            }
            table = &tables[node->argument];
            if (table->type != node->type || table->arity != node->count)
            {
                return CAT89_DOMAIN;
            }
            for (i = 0; i < node->count; ++i)
            {
                if (nodes[args[i]].type != table->args[i])
                {
                    return CAT89_DOMAIN;
                }
            }
            return CAT89_OK;
        case CAT89_EXPR_EQ:
            return node->count == 2 && node->type == bool_type &&
                   nodes[args[0]].type == nodes[args[1]].type ?
                   CAT89_OK : CAT89_DOMAIN;
        case CAT89_EXPR_NOT:
            if (node->count != 1)
            {
                return CAT89_DOMAIN;
            }
            break;
        case CAT89_EXPR_AND:
        case CAT89_EXPR_OR:
            if (node->count == 0)
            {
                return CAT89_DOMAIN;
            }
            break;
        case CAT89_EXPR_IF:
            return node->count == 3 && nodes[args[0]].type == bool_type &&
                   nodes[args[1]].type == node->type &&
                   nodes[args[2]].type == node->type ?
                   CAT89_OK : CAT89_DOMAIN;
        default:
            return CAT89_INVALID;
    }
    return node->type == bool_type &&
           is_bool(nodes, args, node->count, bool_type) ?
           CAT89_OK : CAT89_DOMAIN;
}

static size_t evaluate_node(
    const cat89_expr_node *node, const size_t *args, const size_t *registers,
    const size_t *domains, const cat89_expr_column *columns,
    const cat89_expr_table *tables, size_t row)
{
    const cat89_expr_table *table;
    size_t i;
    size_t value;

    switch (node->op)
    {
        case CAT89_EXPR_CONST:
            return node->argument;
        case CAT89_EXPR_INPUT:
            return columns[node->argument].values[row];
        case CAT89_EXPR_LOOKUP:
            table = &tables[node->argument];
            value = 0;
            for (i = 0; i < node->count; ++i)
            {
                value = value * domains[table->args[i]] + registers[args[i]];
            }
            return table->values[value];
        case CAT89_EXPR_EQ:
            return registers[args[0]] == registers[args[1]] ? 1U : 0U;
        case CAT89_EXPR_NOT:
            return 1U - registers[args[0]];
        case CAT89_EXPR_AND:
        case CAT89_EXPR_OR:
            value = registers[args[0]];
            for (i = 1; i < node->count; ++i)
            {
                if (node->op == CAT89_EXPR_AND)
                {
                    value &= registers[args[i]];
                }
                else
                {
                    value |= registers[args[i]];
                }
            }
            return value;
        case CAT89_EXPR_IF:
            return registers[args[0]] != 0 ?
                   registers[args[1]] : registers[args[2]];
        default:
            return 0;
    }
}

cat89_status cat89_finset_expr_eval(
    const size_t *domains, size_t type_count, size_t bool_type,
    const cat89_expr_node *nodes, size_t node_count,
    const size_t *operands, size_t operand_count,
    const cat89_expr_column *columns, size_t column_count,
    const cat89_expr_table *tables, size_t table_count,
    size_t rows, size_t *out, const cat89_allocator *allocator)
{
    size_t i;
    size_t j;
    size_t r;
    size_t bytes;
    size_t result_bytes;
    size_t *registers;
    size_t *result;
    const size_t *args;
    cat89_status st;

    if (domains == NULL || bool_type >= type_count ||
        domains[bool_type] != 2 || nodes == NULL || node_count == 0 ||
        (operand_count != 0 && operands == NULL) ||
        (column_count != 0 && columns == NULL) ||
        (table_count != 0 && tables == NULL) ||
        (rows != 0 && out == NULL))
    {
        return CAT89_INVALID;
    }
    for (i = 0; i < column_count; ++i)
    {
        if (columns[i].type >= type_count || columns[i].length != rows ||
            (rows != 0 && columns[i].values == NULL))
        {
            return CAT89_INVALID;
        }
    }
    for (i = 0; i < table_count; ++i)
    {
        st = table_shape(&tables[i], domains, type_count);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    for (i = 0; i < node_count; ++i)
    {
        if (nodes[i].type >= type_count || nodes[i].first > operand_count ||
            nodes[i].count > operand_count - nodes[i].first)
        {
            return CAT89_INVALID;
        }
        args = nodes[i].count == 0 ? NULL : operands + nodes[i].first;
        for (j = 0; j < nodes[i].count; ++j)
        {
            if (args[j] >= i)
            {
                return CAT89_INVALID;
            }
        }
        st = check_node(nodes, i, args, domains, bool_type, columns,
                        column_count, tables, table_count);
        if (st != CAT89_OK)
        {
            return st;
        }
    }
    if (rows == 0)
    {
        return CAT89_OK;
    }
    st = cat89_extension_size_mul(node_count, sizeof(*registers), &bytes);
    if (st == CAT89_OK)
    {
        st = cat89_extension_size_mul(rows, sizeof(*result), &result_bytes);
    }
    if (st != CAT89_OK)
    {
        return st;
    }
    registers = cat89_extension_alloc(allocator, bytes);
    if (registers == NULL)
    {
        return CAT89_NOMEM;
    }
    result = cat89_extension_alloc(allocator, result_bytes);
    if (result == NULL)
    {
        cat89_extension_free(allocator, registers);
        return CAT89_NOMEM;
    }
    for (r = 0; r < rows && st == CAT89_OK; ++r)
    {
        for (i = 0; i < node_count; ++i)
        {
            args = nodes[i].count == 0 ? NULL : operands + nodes[i].first;
            registers[i] = evaluate_node(&nodes[i], args, registers, domains,
                                         columns, tables, r);
            if (registers[i] >= domains[nodes[i].type])
            {
                st = CAT89_DOMAIN;
                break;
            }
        }
        if (st == CAT89_OK)
        {
            result[r] = registers[node_count - 1];
        }
    }
    if (st == CAT89_OK)
    {
        memcpy(out, result, result_bytes);
    }
    cat89_extension_free(allocator, result);
    cat89_extension_free(allocator, registers);
    return st;
}

cat89_status cat89_finset_expr_reduce(
    const size_t *values, size_t length, size_t rows, size_t width,
    int universal, size_t *out)
{
    size_t cells;
    size_t i;
    size_t j;
    size_t value;
    cat89_status st;

    if ((universal != 0 && universal != 1) ||
        (length != 0 && values == NULL) || (rows != 0 && out == NULL))
    {
        return CAT89_INVALID;
    }
    st = cat89_extension_size_mul(rows, width, &cells);
    if (st != CAT89_OK)
    {
        return st;
    }
    if (cells != length)
    {
        return CAT89_DOMAIN;
    }
    for (i = 0; i < cells; ++i)
    {
        if (values[i] > 1)
        {
            return CAT89_DOMAIN;
        }
    }
    for (i = 0; i < rows; ++i)
    {
        value = universal != 0 ? 1U : 0U;
        for (j = 0; j < width; ++j)
        {
            if (universal != 0)
            {
                value &= values[i * width + j];
            }
            else
            {
                value |= values[i * width + j];
            }
        }
        out[i] = value;
    }
    return CAT89_OK;
}
