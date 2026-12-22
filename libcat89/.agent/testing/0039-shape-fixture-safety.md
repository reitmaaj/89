# Shape and operad fixtures

Given a built-in finite shape, enumeration must succeed, populate exactly the expected number of owned morphisms, and release the fixture on the empty and nonempty paths. A failed enumeration must not lead to an unchecked write or use of an uninitialized output. Operad profile temporaries must be initialized before any callback result is inspected.
