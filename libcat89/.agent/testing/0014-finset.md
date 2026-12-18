# V2.1 finite ordinals

- Given finite ordinals of sizes 2 and 3, construct total functions by
  copying their index arrays; composition agrees with indexed evaluation.
- Identity and associativity hold extensionally, including the empty domain.
- A nonempty domain cannot map into the empty codomain.
- Incorrect mapping lengths, foreign handles and out-of-range indices fail
  with initialized outputs.
- The backend exports no global enumeration and adds nothing to cat89.h.
- Allocations use the supplied allocator; size arithmetic is checked.
