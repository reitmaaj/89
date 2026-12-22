#ifndef REPL89_HISTORY_H
#define REPL89_HISTORY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <repl89.h>

/* Extended history controls for embedders that drive the session
   programmatically. The core session API in <repl89.h> remains the
   interactive path. */

repl89_status repl89_history_add(repl89 *r, const char *text, size_t len);
void repl89_history_clear(repl89 *r);

#ifdef __cplusplus
}
#endif

#endif /* REPL89_HISTORY_H */
