# Indexed free categories

Given 257 distinct vertex labels and a stable injective hash,
when aliases with equal values are interned after repeated growth,
then the same borrowed handles are returned and exactly 257 equality
callbacks are invoked during insertion and alias lookup.
Given a constant hash, distinct labels remain distinct and equal aliases
intern to the same handle. Edge endpoints use the same canonical objects.
The original unindexed constructor remains valid without a hash.
A foreign backend passed to free_obj fails with NULL output.

When growth allocation fails, and when growth succeeds but new vertex
allocation fails, the output is NULL and all sixteen earlier canonical
handles remain interned. Retry succeeds after disabling the fault.
