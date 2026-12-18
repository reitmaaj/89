# libcat89 testing scenarios (BDD) - hierarchical header layout

## 0013-layout-scenarios.md

The flat `include/cat89_ext.h` is migrated to the hierarchical installed
layout required by `API.md`. One header is created per symbol namespace, and
the extension-family dependencies are declared explicitly.

- SCENARIO installed headers: GIVEN the checked-in public headers WHEN the
  API convention gate inspects `include/` THEN the public headers are
  `cat89.h` plus exactly the named extensions `cat89/functor.h`,
  `diagram.h`, `cone.h`, `cocone.h`, `limit.h`, `colimit.h`, `opposite.h`,
  `product.h`, `iso.h`, `split.h`, `nat.h`, `arrow.h`, `comma.h`,
  `coslice.h`, `slice.h`, `thin.h`, `free.h`, `find.h`, `finite.h`,
  `shape.h` and `check.h`, and no flat `cat89_ext.h` remains.
- SCENARIO dependency direction: GIVEN each named header WHEN it is compiled
  standalone in strict C89 THEN it includes `<cat89.h>` and only its
  declared family dependencies (`diagram>functor`, `cone>diagram`,
  `cocone>cone`, `limit>cone`, `colimit>cocone`, `iso>split`,
  `nat>functor`, `comma>functor`, `find>limit`, `find>colimit`, and the
  `check` dependencies), and it includes no unrelated sibling.
- SCENARIO symbol namespace: GIVEN the built archive WHEN the symbol audit
  enumerates its exported symbols THEN every extension symbol carries the
  `cat89_<name>_*` namespace of its header and no `cat89_ext_*` symbol
  remains.
- SCENARIO tracked public headers: GIVEN a fresh checkout WHEN
  `git status` is inspected THEN `include/cat89.h` and every
  `include/cat89/*.h` header are tracked (the flat-header ignore rule that
  hid them is repaired).
- SCENARIO behavior preserved: GIVEN the converted library WHEN `just test`
  runs THEN the smoke and unit suites still pass unchanged.
