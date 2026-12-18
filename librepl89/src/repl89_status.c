/* repl89_status.c - status inspection (CONVENTIONS.md section 14).
 *
 * Both functions are total: an unknown integer value yields a defined
 * fallback. Neither allocates; both return immutable static storage.
 */

#include <repl89.h>

const char *repl89_status_name(repl89_status status)
{
    if (status == REPL89_OK)
    {
        return "OK";
    }
    if (status == REPL89_ENOMEM)
    {
        return "ENOMEM";
    }
    if (status == REPL89_EIO)
    {
        return "EIO";
    }
    if (status == REPL89_ETTY)
    {
        return "ETTY";
    }
    if (status == REPL89_EUTF8)
    {
        return "EUTF8";
    }
    if (status == REPL89_EINVAL)
    {
        return "EINVAL";
    }
    if (status == REPL89_ESTATE)
    {
        return "ESTATE";
    }
    return "UNKNOWN";
}

const char *repl89_status_message(repl89_status status)
{
    if (status == REPL89_OK)
    {
        return "success";
    }
    if (status == REPL89_ENOMEM)
    {
        return "allocation failed";
    }
    if (status == REPL89_EIO)
    {
        return "input/output failed";
    }
    if (status == REPL89_ETTY)
    {
        return "terminal operation failed";
    }
    if (status == REPL89_EUTF8)
    {
        return "malformed UTF-8";
    }
    if (status == REPL89_EINVAL)
    {
        return "invalid argument";
    }
    if (status == REPL89_ESTATE)
    {
        return "operation forbidden in the current state";
    }
    return "unknown status";
}
