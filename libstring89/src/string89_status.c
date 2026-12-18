/* string89_status.c - status inspection (CONVENTIONS.md section 14).
 *
 * Both functions are total: an unknown integer value yields a defined
 * fallback. Neither allocates; both return immutable static storage.
 */

#include <string89.h>

const char *string89_status_name(string89_status status)
{
    if (status == STRING89_OK)
    {
        return "OK";
    }
    if (status == STRING89_EINVAL)
    {
        return "EINVAL";
    }
    if (status == STRING89_ENOMEM)
    {
        return "ENOMEM";
    }
    if (status == STRING89_EUTF8)
    {
        return "EUTF8";
    }
    if (status == STRING89_ERANGE)
    {
        return "ERANGE";
    }
    if (status == STRING89_EBOUND)
    {
        return "EBOUND";
    }
    return "UNKNOWN";
}

const char *string89_status_message(string89_status status)
{
    if (status == STRING89_OK)
    {
        return "success";
    }
    if (status == STRING89_EINVAL)
    {
        return "invalid argument";
    }
    if (status == STRING89_ENOMEM)
    {
        return "allocation failed";
    }
    if (status == STRING89_EUTF8)
    {
        return "malformed UTF-8";
    }
    if (status == STRING89_ERANGE)
    {
        return "offset out of range";
    }
    if (status == STRING89_EBOUND)
    {
        return "offset is not a scalar boundary";
    }
    return "unknown status";
}
