/* dlx89_status.c - status inspection (CONVENTIONS.md section 14).
 *
 * Both functions are total: an unknown integer value yields a defined
 * fallback. Neither allocates; both return immutable static storage.
 */

#include <dlx89.h>

const char *dlx89_status_name(dlx89_status status)
{
    if (status == DLX89_OK)
    {
        return "OK";
    }
    if (status == DLX89_EUTF8)
    {
        return "EUTF8";
    }
    if (status == DLX89_ETOKEN)
    {
        return "ETOKEN";
    }
    if (status == DLX89_ESTRING)
    {
        return "ESTRING";
    }
    if (status == DLX89_EINTEGER)
    {
        return "EINTEGER";
    }
    if (status == DLX89_ESYNTAX)
    {
        return "ESYNTAX";
    }
    if (status == DLX89_ENFC)
    {
        return "ENFC";
    }
    if (status == DLX89_EFACT)
    {
        return "EFACT";
    }
    if (status == DLX89_EUNSAFE)
    {
        return "EUNSAFE";
    }
    if (status == DLX89_ELIMIT)
    {
        return "ELIMIT";
    }
    if (status == DLX89_ENOMEM)
    {
        return "ENOMEM";
    }
    if (status == DLX89_EINVAL)
    {
        return "EINVAL";
    }
    if (status == DLX89_EIO)
    {
        return "EIO";
    }
    if (status == DLX89_EINTERNAL)
    {
        return "EINTERNAL";
    }
    return "UNKNOWN";
}

const char *dlx89_status_message(dlx89_status status)
{
    if (status == DLX89_OK)
    {
        return "success";
    }
    if (status == DLX89_EUTF8)
    {
        return "input is not well-formed UTF-8";
    }
    if (status == DLX89_ETOKEN)
    {
        return "unrecognized token";
    }
    if (status == DLX89_ESTRING)
    {
        return "malformed string literal";
    }
    if (status == DLX89_EINTEGER)
    {
        return "malformed integer literal";
    }
    if (status == DLX89_ESYNTAX)
    {
        return "syntax error";
    }
    if (status == DLX89_ENFC)
    {
        return "identifier is not in Unicode Normalization Form C";
    }
    if (status == DLX89_EFACT)
    {
        return "fact argument is not a constant";
    }
    if (status == DLX89_EUNSAFE)
    {
        return "head variable does not occur in the rule body";
    }
    if (status == DLX89_ELIMIT)
    {
        return "input exceeds an implementation limit";
    }
    if (status == DLX89_ENOMEM)
    {
        return "allocation failed";
    }
    if (status == DLX89_EINVAL)
    {
        return "invalid argument";
    }
    if (status == DLX89_EIO)
    {
        return "sink reported failure";
    }
    if (status == DLX89_EINTERNAL)
    {
        return "internal invariant violated";
    }
    return "unknown status";
}
