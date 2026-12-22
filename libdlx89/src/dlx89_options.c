/* dlx89_options.c - default implementation limits and parse options.
 *
 * Limits are deliberately generous finite caps. A zero field means "no
 * limit", so a caller can zero the structure to remove every cap. Exceeding a
 * cap is an implementation limit (DLX89_ELIMIT), not invalid DLX.
 */

#include <dlx89.h>
#include <stddef.h>

void dlx89_limits_default(dlx89_limits *limits)
{
    if (limits == NULL)
    {
        return;
    }
    limits->max_input_bytes = 268435456ul; /* 256 MiB */
    limits->max_identifier_bytes = 4096ul;
    limits->max_string_bytes = 16777216ul; /* 16 MiB */
    limits->max_integer_digits = 1000000ul;
    limits->max_arity = 65535ul;
    limits->max_clauses = 10000000ul;
    limits->max_body_atoms = 10000000ul;
    limits->max_terms = 100000000ul;
}

void dlx89_options_init(dlx89_options *options)
{
    if (options == NULL)
    {
        return;
    }
    dlx89_alloc_init(&options->alloc);
    options->limits = NULL;
}
