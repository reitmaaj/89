# Fault allocator bookkeeping

Given a registered block, locate the slot before reallocating. On failure it remains unchanged; on success replace that same slot with the new pointer and size without examining the invalidated old pointer. Unknown and cross-domain blocks must be rejected before dereferencing an allocation header.
