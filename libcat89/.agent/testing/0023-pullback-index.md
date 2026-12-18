# Reusable pullback index

An immutable right leg can be indexed once and reused across pullbacks
with different left legs. Holding an owned reference prevents reuse of
a freed pointer as a cache hit. Changing the right leg replaces the
one-entry cache only after successful construction and retain. The
resulting lexicographic pair order and universal property are unchanged.
Existing limits do not depend on the cached index after construction.
