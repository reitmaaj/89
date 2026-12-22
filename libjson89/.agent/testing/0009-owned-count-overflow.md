# Reject unrepresentable container counts before traversal

Given a live child and an initialized member, when an array or object is requested with an unrepresentable element count, then construction returns JSON89_EINVAL before reading any element beyond the supplied first entry, leaves the output unchanged, and retains no references.
