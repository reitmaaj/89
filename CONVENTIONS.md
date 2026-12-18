# lib*89 development conventions

Status: family-wide conventions, revised 2026-12-17.

These conventions apply to new development and substantive revisions of lib*89
libraries. **Must** denotes a requirement; **should** denotes a default from
which a documented, technically justified departure is permitted. Existing
repository-specific contracts remain in effect unless explicitly revised.

## 1. Design principles

- Keep public contracts minimal, complete and unopinionated.
- Maximize the meaningful private unit-test surface. Prefer small, cohesive
  functions and explicit private structs, including structs used only once.
- Separate mechanism from policy. Expose mechanisms sufficient for callers to
  implement their own policies without bypassing the library.
- Prefer explicit state, ownership, lifetimes and dependencies. Avoid hidden
  mutable global state.
- Prefer portable idiomatic C over patterns imported from other languages.
- Introduce abstractions, dependencies and architectural divisions only when
  justified by the problem.

Public minimalism must not come at the expense of internal articulation,
correctness or testability.

## 2. Architectural nomenclature

The family recognizes two general architectural concepts:

| Term | Meaning |
| --- | --- |
| **Core** | The irreducible abstractions, contracts, invariants and mechanisms that define the library. |
| **Extensions** | Additional functionality built on or expressed through the core, without defining the core itself. |

These concepts do not impose two mandatory directories, two build targets, or
a fixed number of architectural layers. A small library may remain a single
cohesive unit.

Use more specific names whenever they convey a component's actual semantic
responsibility:

| Term | Meaning |
| --- | --- |
| `backends` | Interchangeable implementations of a common contract. |
| `adapters` | Integration with external libraries, protocols or systems. |
| `modules` | Independently selectable functional components, when no more precise name fits. |
| `algorithms` | Alternative or supplementary computational procedures. |
| `strategies` | Interchangeable decision or selection procedures. |
| `codecs` | Encoders and decoders for representations or formats. |

The list is illustrative, not exhaustive. These names describe roles rather
than mandatory tiers. A backend or adapter may constitute an extension in the
architectural sense without residing in an `extensions/` directory.

Do not use `stdlib` as the name of a lib*89 architectural layer. It conflicts
with established C terminology and suggests an authoritative set of standard
implementations. Do not replace it with another compulsory tier.

A component's semantic responsibility determines its name. Optionality,
compilation model, packaging and external dependencies remain orthogonal
properties. An extension need not introduce dependencies; a backend need not
be dynamically loaded; an adapter need not be separately distributed.

### Illustrative layouts

An MCMC library might contain:

```text
src/
    core/
    extensions/       # samplers such as Metropolis and Gibbs
    adapters/         # external numerical-library integrations
```

A multiset-rewriting library might contain:

```text
src/
    core/
    extensions/       # parser and printer
    backends/         # heap and SQLite implementations
```

Neither layout constitutes a mandated repository structure.

## 3. Language and compiler portability

All maintained C code, including C tests and examples, must compile under
both GCC and Clang in strict pedantic C89 and C23 modes. The only explicit
language-extension allowance in C89 is `long long` (including its unsigned
form and associated integer literals). C23 compilation must remain pedantic.

The required build matrix is:

| Compiler family | C89 + long long | C23 | C++98 + long long | Latest published ISO C++ |
| --- | --- | --- | --- | --- |
| GCC | Compile and test | Compile and test | Include, link and execute | Include, link and execute |
| Clang | Compile and test | Compile and test | Include, link and execute | Include, link and execute |

Use `-std=c89 -pedantic-errors -Wno-long-long` for the C89 leg and
`-std=c23 -pedantic-errors` for the C23 leg. Use `-std=c2x` for an older
compiler only if its support suffices for the intended C23 check; report that
substitution rather than silently treating it as full C23 verification.
`-Wno-long-long` expresses the C89 exception on GCC and Clang; `-flong-long`
is not a portable flag for these compilers.

Default additional diagnostics:

```text
-Wall -Wextra -Werror
-Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition
-Wshadow -Wundef -Wformat=2 -Wconversion -Wsign-conversion
```

Do not use blanket warning suppression to obtain a passing build. Any further
compiler-specific exception must have a concrete justification. C++ and other
language adapters, if present, follow their own language standards; the C89/C23
requirement still applies to their C interfaces and C implementation units.

### C++ interoperability

All public C interfaces must support consumption from C++98 and the latest
published ISO C++ standard (C++23 as the initial baseline) under both GCC and
Clang. The explicit `long long` exception also applies to C++98. Use
`-std=c++98 -pedantic-errors -Wno-long-long` for the older C++ leg and the
appropriate strict standard mode for the newer leg. Update the newer leg as
new ISO C++ standards become available; report compiler support limitations
and any provisional standard-mode substitutions explicitly. Preview standards
may provide additional checks but do not replace the required published standard.

Every public C header must provide its own C linkage guards around declarations
requiring C linkage, with ordinary include guards and any necessary standard
header inclusions. For example:

```c
#ifndef FOO89_H
#define FOO89_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Public declarations. */

#ifdef __cplusplus
}
#endif

#endif
```

Public C headers must avoid C-only syntax incompatible with the required C++
standards and identifiers reserved in C++. They must not require callers to
wrap their inclusions in `extern "C"` manually.

CI must verify, for both compiler families and both C++ standard endpoints:

- Independent inclusion of each public C header in a C++ translation unit.
- Combined and repeated inclusion of public C headers, including differing
  inclusion orders.
- Linking representative C++ clients against the actual library compiled
  separately as C, covering both required C language modes.
- Successful execution of representative public API smoke tests, including
  callback interoperability where applicable.

Use the C++ compiler driver for linking C++ clients and apply strict diagnostics
appropriate to C++; do not indiscriminately pass C-only warning flags. Where
public interfaces belong to optional components, test those interfaces in
builds enabling the relevant components.

Private headers and C implementation units need not compile as C++. Do not
restrict idiomatic private C implementation solely to achieve C++ source
compatibility.

Avoid undefined behavior and reliance on unspecified or implementation-defined
behavior where portability depends on it. Check arithmetic, allocation sizes,
index bounds and resource lifetimes as appropriate.

The former **Green C** requirement is suspended. Do not introduce Green C
workarounds or restrictions solely for compliance with that former requirement.

### Mandatory clang-tidy analysis

All maintained library code, tests, examples, public and private headers, and
language adapters must pass every applicable clang-tidy check, including the
Clang Static Analyzer checks exposed through clang-tidy. Treat all diagnostics
from enabled checks as errors. Passing the default clang-tidy check set alone
does not satisfy this requirement.

Each repository must provide a version-controlled `.clang-tidy` configuration
and a reproducible build or CI target for analysis. Start from the complete
check inventory (`Checks: '*'`, `WarningsAsErrors: '*'`) and exclude only
individually justified inapplicable or incompatible checks. Consult
`clang-tidy --checks='*' --list-checks` for the installed version's inventory;
review newly available checks whenever the toolchain changes.

- Run analysis using accurate compilation commands, including language modes,
  preprocessor definitions, include paths and optional-component configurations.
  Cover C89 and C23 builds, and the required C++ interoperability translation
  units in their respective C++ modes. Analyze maintained headers through
  translation units that exercise them; include diagnostics in project headers.
- A check may be excluded only for a documented technical reason, such as
  language or platform inapplicability, a conflict with a mandatory family
  convention, or an incompatible specialized coding standard. Prefer check
  options that reconcile the check with the conventions over disabling it.
- Fix valid findings. Do not disable checks because they expose existing defects,
  require substantial work, or report a large number of diagnostics. Do not
  blanket-disable check families merely to obtain a passing analysis.
- For a demonstrated false positive or unavoidable intentional construct, use
  the narrowest check-specific suppression with an adjacent justification.
  Record repository-wide exclusions and their rationales in the configuration
  or accompanying documentation. Do not use unrestricted `NOLINT` suppressions.
- Third-party code outside the project's maintenance responsibility need not
  satisfy the project's checks. Do not use header filters, generated-code
  labels or source exclusions to conceal findings in maintained project code.
- CI must fail on unsuppressed applicable diagnostics, invalid configurations,
  or analysis failures. Record the clang-tidy version and report any unavailable
  checks or unsupported language modes; do not claim an unexecuted check passed.

This requirement supplements, rather than replaces, strict compiler diagnostics,
unit tests, sanitizer runs and C++ interoperability checks. It does not
reinstate Green C restrictions.

Reference: [LLVM clang-tidy documentation](https://clang.llvm.org/extra/clang-tidy/).

### Additional mandatory static analysis

In addition to clang-tidy and strict compiler diagnostics, each repository
must provide reproducible analysis targets and required CI merge checks for:

| Analyzer | Required scope |
| --- | --- |
| GCC `-fanalyzer` | Interprocedural analysis of maintained C code in C89 and C23 modes. |
| Cppcheck | Independent analysis of maintained code in the required C and applicable C++ modes. |
| Clang Static Analyzer with cross-translation-unit (CTU) analysis | Analysis of paths crossing translation-unit boundaries in the required language modes where supported. |

Use the same exclusion-based policy as for clang-tidy: enable all relevant
checks, fix valid findings, fail on unresolved applicable diagnostics, and
record technical justifications for exclusions and narrowly scoped suppressions.
Do not treat one analyzer's success as a substitute for another's execution.

- Run GCC `-fanalyzer` separately from optimized builds, using `-O0` and
  `-Werror` as defaults. Enable all additional applicable analyzer warnings;
  investigate analysis complexity limits and incomplete paths rather than
  treating incomplete analysis as proof of correctness.
- Run Cppcheck against accurate compilation databases, with `--enable=all`,
  `--inconclusive` and `--error-exitcode=1` as defaults. Enable additional
  applicable checks not included by `all`. Select the appropriate supported
  language standard and target model for each run. Keep suppressions and
  configuration under version control.
- Run Clang Static Analyzer with CTU enabled, using CodeChecker or an equivalent
  supported orchestration mechanism. Ordinary clang-tidy analyzer checks or
  non-CTU `scan-build` runs do not satisfy the CTU requirement. Generate the
  required cross-unit index from the actual build configuration.
- Cover maintained implementation units, tests, examples, adapters and project
  headers, including optional components and relevant conditional-compilation
  configurations. Analyze C++ interoperability clients in their required
  standards where the tool supports those modes.
- Record tool versions, executed configurations and coverage limitations.
  Fail on analysis failures or unexpected missing results. Explicitly document
  genuine toolchain limitations and run the supported configurations; never
  report an unsupported or unexecuted analysis as a pass. Review limitations
  and newly available checks on toolchain upgrades.

### Mandatory structural and link-time checks

Verify the actual built artifacts, not just source-level declarations.

| Check | Requirement |
| --- | --- |
| Public symbol namespace | Check externally defined project symbols against the library namespace and an explicit inventory of supported public symbols. |
| Private symbol visibility | Prevent unintended private exports from shared libraries; check static archives for unintended externally linked project symbols as appropriate. |
| External dependencies | Compare external symbol references and linked dependencies against declared dependencies, accounting for compiler runtimes and platform conventions. |
| Unresolved shared-library symbols | Reject unintended unresolved dependencies at link time using `--no-undefined`, `-z defs` or the platform equivalent where supported. |
| Link-time type consistency | Perform GCC LTO builds with applicable link-time diagnostics enabled and treated as errors, including `-Werror=lto-type-mismatch` where supported. |
| Unused functions and declarations | Reject applicable findings from compiler and static-analysis checks; preserve intentional public interfaces and documented configuration-dependent code. |
| Stable ABI compatibility | Compare supported ABI artifacts against the previous applicable stable release using `abidiff` or an equivalent tool. Gate stable releases on compatibility or an explicitly approved and documented ABI transition. |

Use `nm`, `readelf` or equivalent platform tools for symbol and dependency
inspection. Maintain machine-readable public symbol inventories where applicable.
Do not confuse undefined imports in a correctly linked shared object with
unresolved link errors, or demand shared-library visibility controls from
static archives. Account explicitly for weak symbols, platform-generated
symbols and deliberately exposed integration interfaces.

Run the applicable structural and link-time checks as merge gates. ABI checks
apply to releases and changes governed by an established stable ABI contract;
no stable ABI baseline is implied for an unreleased library.

### Recommended and library-specific static verification

- Use CodeQL for additional security and interprocedural data-flow analysis.
- Use Include What You Use or equivalent tooling to identify redundant header
  dependencies, subject to the public header self-sufficiency contract.
- Use `clang-format --dry-run --Werror` where a version-controlled format
  configuration expresses the repository's conventions.
- Consider Frama-C for abstract interpretation and deductive verification, and
  CBMC for bounded model checking of critical algorithms and invariants.
  Specify the assumptions, bounds and properties checked; do not present
  bounded results as unrestricted proofs.
- Use Sparse for relevant type, address-space and contextual annotation checks,
  and Coccinelle for project-specific semantic patterns, when justified.

Formal verification remains library-specific. Do not universally mandate MISRA,
CERT C or any other complete prescriptive coding standard; applicable individual
checks remain desirable. None of the general-purpose static analyzers proves
arbitrary program correctness.

## 4. Private implementation and tests

- Decompose complex algorithms into focused private operations with explicit
  inputs, outputs, intermediate state and invariants.
- Use cohesive private structs liberally, even for one-off operations, where
  they make state, invariants or intermediate computations independently testable.
- Prefer test access through private headers, private compilation units, or
  test-only translation units. Do not enlarge the supported public API merely
  to expose internals to tests.
- Avoid decomposition that creates trivial wrappers without improving semantic
  clarity, testability or maintainability.

Test private functions, intermediate computations, state transitions and
invariants directly, as well as public API behavior. Include boundary cases,
invalid input, allocation and dependency failures, cleanup and error atomicity
where applicable. Add property-based, differential, integration and regression
tests as justified by the library's semantics.

An indicative target is a 3:1 ratio of test code to production code. This is a
heuristic, not a coverage metric or a mechanical acceptance criterion.

Run the C test suite across the required C compiler matrix and the C++
interoperability checks across the required C++ matrix. Add optimized and
unoptimized builds, and 32-bit/64-bit checks where supported and relevant.
Benchmarks should measure meaningful workloads and protect against material
performance or resource regressions.

### Mandatory ASan and UBSan merge gate

Every change must pass AddressSanitizer (ASan) and UndefinedBehaviorSanitizer
(UBSan) before merging into `main` or an equivalent protected integration or
release branch. This requirement applies to the actual merge candidate, not
merely an earlier revision of the feature branch.

- Provide a reproducible repository test target and required CI status checks
  for both sanitizers. Enable branch protection or an equivalent merge gate
  wherever supported; do not merge on a failed, skipped or missing check.
- Build the maintained implementation and test translation units with sanitizer
  instrumentation and link executables with the corresponding sanitizer runtime.
  Run the full applicable test suite, including private unit tests, integration
  tests, regression tests and C++ interoperability smoke tests. Exercise optional
  components in the configurations that enable them.
- Cover GCC and Clang in both required C language modes on supported targets.
  Use separate or combined sanitizer runs, provided both sanitizers execute
  and every finding causes failure. Enable leak detection where supported.
- Recommended instrumentation flags for combined runs:

  ```text
  -g -O1 -fno-omit-frame-pointer
  -fsanitize=address,undefined -fno-sanitize-recover=all
  ```

  Pass the sanitizer selection at link time as well. Configure the runtimes
  to halt on findings (`ASAN_OPTIONS=halt_on_error=1` and
  `UBSAN_OPTIONS=halt_on_error=1`).
- Fail the gate on any sanitizer diagnostic, detected leak, test failure,
  instrumentation or runtime initialization failure, or unexpected termination.
  Do not disable instrumentation or suppress valid findings to obtain a pass.
  Any suppression for a demonstrated tool defect or external dependency must
  be narrowly scoped, technically justified and documented.
- Report unsupported sanitizer/compiler/platform combinations explicitly.
  Such limitations do not waive the gate: require successful ASan and UBSan
  runs on supported configurations before integration. Record the toolchain,
  configurations and results so the check can be reproduced.

Sanitizer checks supplement strict compilation, clang-tidy and ordinary tests;
none substitutes for another. Passing sanitizer runs establish only the absence
of detected violations along the exercised execution paths, not proof of memory
safety or absence of undefined behavior.

## 5. Public API and coding conventions

| Element | Default convention |
| --- | --- |
| Repository | `libfoo89` |
| Public functions and types | `foo89_*` |
| Public constants and macros | `FOO89_*` |
| Private identifiers | `foo89_priv_*` |
| Brace style | Allman |
| Buffer interfaces | Pointer and explicit length |
| Status codes, when applicable | Zero success, negative errors, positive ordinary outcomes |

- Prefer opaque public structs for implementation-dependent state and
  transparent structs for semantic values.
- Prefer caller-owned storage where practical; document allocation, ownership,
  borrowing, lifetime, nullability and destruction contracts explicitly.
- Document error semantics and whether an operation preserves state on failure.
  Prefer error-atomic and deterministic operations where the semantics permit.
- Keep dependencies minimal and explicit. Avoid unnecessary coupling between
  sibling libraries and mandatory allocator abstractions without a concrete need.
- Do not introduce convenience APIs, redundant wrappers or speculative
  extension points without demonstrated utility.
- Document thread-safety, reentrancy and resource constraints when relevant.

## 6. Engineering priorities

Use the following default ordering when resolving design tradeoffs:

1. Semantic correctness.
2. Portability.
3. Testability.
4. Public API minimalism.
5. Composability.
6. Maintainability.
7. Resource efficiency.
8. Performance.

The ordering is guidance, not a requirement to disregard explicit performance
or resource contracts. Optimize with measured evidence and preserve correctness
and testability.

## 7. Applying these conventions

New code must satisfy the mandatory requirements. Apply the remaining defaults
with judgment and record material departures in repository documentation.
Do not rename existing directories, break public interfaces, or introduce
architectural layers solely to achieve nomenclatural conformity. Adopt the
terminology during new design and justified revisions; preserve compatibility
or plan explicit migrations when existing contracts need to change.

### Consolidated acceptance and merge gates

Before integration into `main` or an equivalent protected branch, the actual
merge candidate must satisfy all applicable mandatory checks:

| Category | Gate |
| --- | --- |
| Language conformance and diagnostics | GCC and Clang, strict C89 and C23, with the explicit C89 `long long` exception. |
| C++ interoperability | Both compiler families, C++98 and latest published ISO C++; include, link and execute against separately compiled C implementations. |
| Functional verification | Complete applicable unit, integration and regression suites. |
| Static analysis | clang-tidy, GCC `-fanalyzer`, Cppcheck and Clang Static Analyzer CTU. |
| Structural verification | Public symbol namespace, private visibility, external dependencies and link resolution. |
| Link-time analysis | Applicable LTO diagnostics. |
| Dynamic analysis | ASan and UBSan, with zero findings. |
| ABI compatibility | Where an established stable ABI contract applies. |

Configure required CI status checks and branch protection or an equivalent
integration gate. Do not merge on a failed, unexpectedly skipped or missing
mandatory check. Document genuine inapplicability and toolchain limitations
as specified above; require successful runs for supported configurations.
Optional and recommended checks do not become universal merge gates unless
adopted explicitly by the repository.

### Build-language portability

New and migrated Makefiles must use the intersection of POSIX.1-2017 Make
and native GNU Make. Test under GNU Make and an independent POSIX Make
implementation; do not substitute a GNU compatibility mode for the latter.
Use explicit rules, portable macro assignments and dependency prerequisites.
Make linting is deferred. GNU-only syntax is not an accepted default.

New and migrated shell scripts and Make recipes must use the intersection of
POSIX.1-2017 sh and native Bash. Run ShellCheck with `--shell=sh` and
`--shell=bash`, treating diagnostics in either mode as failures. Execute
representative workflows under dash and ordinary Bash, not Bash POSIX mode.
Move substantial recipes into independently lintable scripts. Prefer POSIX
utility interfaces; document necessary tool-specific exceptions.

Retire Just after preserving each library's existing build, test and analysis
capabilities. Keep libraries independently buildable and distributable. Build
commands must not fetch or install dependencies implicitly. The staged migration
and remaining legacy exceptions are recorded in `docs/build-migration.md`.
Existing mandatory verification gates remain in force throughout migration.
