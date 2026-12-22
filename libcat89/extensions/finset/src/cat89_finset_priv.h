#ifndef CAT89_FINSET_PRIV_H
#define CAT89_FINSET_PRIV_H

#include <cat89/finset.h>

/* Packed predicate implementation shared only within this extension. */
cat89_status cat89_priv_finset_top(cat89_category *c, const cat89_obj *a,
                                   const cat89_obj *truth, cat89_mor **out);
cat89_status cat89_priv_finset_boolean(cat89_category *c, cat89_mor *p,
                                       cat89_mor *q, int op, cat89_mor **out);
cat89_status cat89_priv_finset_exists(cat89_category *c, cat89_mor *f,
                                      cat89_mor *p, cat89_mor **out);

#endif
