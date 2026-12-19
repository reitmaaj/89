/* cat89_status.c - single status domain (CONVENTIONS.md section 14). */

#include <cat89.h>

const char *cat89_status_name(cat89_status status)
{
    switch (status)
    {
    case CAT89_OK:
        return "OK";
    case CAT89_NOT_FOUND:
        return "NOT_FOUND";
    case CAT89_INVALID:
        return "INVALID";
    case CAT89_DOMAIN:
        return "DOMAIN";
    case CAT89_NOT_SUPPORTED:
        return "NOT_SUPPORTED";
    case CAT89_NOMEM:
        return "NOMEM";
    case CAT89_CALLBACK:
        return "CALLBACK";
    default:
        return "UNKNOWN";
    }
}

const char *cat89_status_message(cat89_status status)
{
    switch (status)
    {
    case CAT89_OK:
        return "success";
    case CAT89_NOT_FOUND:
        return "no matching object or morphism";
    case CAT89_INVALID:
        return "invalid argument or precondition";
    case CAT89_DOMAIN:
        return "object or morphism belongs to a different category";
    case CAT89_NOT_SUPPORTED:
        return "operation is not supported";
    case CAT89_NOMEM:
        return "allocation failed";
    case CAT89_CALLBACK:
        return "backend callback failed";
    default:
        return "unknown status";
    }
}
