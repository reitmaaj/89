# Finite presentations

An immutable generating graph and equations between parallel typed words
present a category. Identity words are typed empty paths. Composition is
concatenation of representatives; equations generate semantic congruence.
The category backend deliberately supplies no general decidable equality.

The comparison procedure performs breadth-first bidirectional equation
replacement in all typed contexts. A found derivation proves equality.
If the search closes without omitting a word, the congruence component is
exhausted and distinctness is proved. A length or state limit that omits
a word prevents such a conclusion. Empty-side equations are matched only
at vertices with the required type. This is not a Knuth-Bendix completion
engine or general decision procedure. The immutable presentation also
serves as a finite C-set schema.
