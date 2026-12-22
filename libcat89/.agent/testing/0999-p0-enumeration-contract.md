# Enumeration result contracts

## Optional enumeration operation

Given a finite fixture and an enumeration adapter that implements opening and
closing but omits the corresponding next operation,
when a caller requests the next object, morphism or hom-set member,
then the status is NOT_SUPPORTED and the result is empty.

The adapter retains normal iterator ownership and releases all acquired
morphisms through the original category.

## Nonunique universal arrows

Given the finite reference fixtures, including a groupoid with multiple
endomorphisms, the initial and terminal search distinguishes unique arrows
from nonunique ones, and an unsuccessful search returns no object.
