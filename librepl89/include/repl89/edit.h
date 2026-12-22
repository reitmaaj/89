#ifndef REPL89_EDIT_H
#define REPL89_EDIT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <repl89.h>

/* Extended editing and presentation controls. These are the embedder-facing
   entry points used by non-interactive drivers; the core session API in
   <repl89.h> remains the interactive path. */

repl89_status repl89_edit_submit(repl89 *r);
repl89_status repl89_edit_cancel(repl89 *r);

repl89_status repl89_edit_insert(repl89 *r, const char *text, size_t len);

repl89_text repl89_edit_text_get(const repl89 *r);

repl89_status repl89_edit_resize(repl89 *r);
repl89_status repl89_edit_hide(repl89 *r);
repl89_status repl89_edit_show(repl89 *r);

#ifdef __cplusplus
}
#endif

#endif /* REPL89_EDIT_H */
