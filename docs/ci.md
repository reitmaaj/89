# Migration verification and CI

Current scope: eleven libraries. The standalone libdldb89 project has been
removed from the migration candidate, import manifest and CI inventory.
Earlier sections below record historical imports and verification.

The import commit preserves all ten public source trees unchanged. The
subsequent CI commit changes only monorepo infrastructure. Repository-level
workflows are required because GitHub Actions does not discover nested
workflow directories. Each library wrapper uses path filters for itself,
its public dependencies and shared CI files. The reusable workflow runs:

- GCC 14 and Clang 19, strict C89 (long long exception) and C23, with real
  native unit/integration suites. C++98 and C++23 header inclusion, repeated
  inclusion in different orders, and real C library linkage/execution use
  both compiler families and C implementation language modes.
- ASan and UBSan in each compiler/C-standard configuration, with leak
  detection. GCC LTO and -fanalyzer in each C language mode.
- clang-tidy (all enabled checks, errors), Cppcheck (all, inconclusive findings
  fail), and CodeChecker Clang Static Analyzer CTU, from actual compiler
  invocations, including compiled tests and examples. No blanket exclusions.
- Static archive namespace and declared-symbol inventory, whole-archive
  link resolution and linked-dependency reports in the LTO jobs.
- MSVC C11 and C++ latest portability compilation, archive linkage and smoke
  execution; MSVC does not offer a strict C89/C23 equivalent.
- Repository-native convention, Valgrind, 32-bit and coverage checks where
  the imported build provides them. The Green C requirement is suspended.
- Existing libcat89 optional Z3, HiGHS, Boost and OpenSpiel jobs, adapted to
  the new layout.

The compiler driver replaces the hardcoded C language mode of native recipes
without editing the imported code. It applies sanitizer and analyzer flags to
compilation and linkage. The commands log records invocations and reconstructs
compile-only entries for multi-source link commands. The initial public-symbol
inventories were extracted from public headers and require human review;
private static-archive symbols may need individually documented exceptions.
ABI comparisons require a designated stable release baseline and do not yet
run. The dependency report is not yet a reviewed external-symbol allowlist.
Full cross-unit analysis of mutually exclusive configurations, optional
adapter static-analysis coverage, callback-specific C++ clients, analyzer
version/standard capability auditing, public symbol inventory review and
branch protection remain outstanding. Do not interpret these as passing gates.

Phase one deliberately omits pmri (depends on non-public librepl89); PMR core,
text, fault and adventure tests use the imported public siblings.

Known initial GCC 14/C89 results: string89, dlq89, dlx89, pmr89 and mcmc89
passed native tests and the added C++ checks. cat89 and datalog89 failed
C++ linkage; json89 references missing tracked json89/value.h;
unicode89's normalization conformance test failed strict C89 compilation
(e.g. strtok_r). dldb89 requires SQLite development headers, unavailable
in the local test environment. These are findings to repair, not reasons
to weaken the gates. Additional CI findings are expected.

## Phase two: standalone repairs

The migration branch retains the same ten public library directories and
dependency topology. No private source, dependency fetching, or new package
management enters this phase.

- Cat89 and Datalog89 headers now provide C linkage for C++ clients. Real
  allocator/store callbacks and a Cat89 extension client are exercised in
  C++98 and C++23, against the C archive.
- JSON89 restores the absent `json89/value.h` owned-value interface from the
  implementation and documentation, with tests for allocation and C++
  linkage. The original missing header cannot establish historical enum
  numeric values; the recovered declaration uses the documented type order
  null, boolean, number, string, array, object (0 through 5).
- Unicode89 replaces the non-C89 conformance tokenizer, rejects incomplete
  or invalid rows and bounds field and code-point parsing. The local
  conformance run checks 20,034 normalization and 766 grapheme rows.
- String89's existing C++ layout test now compiles in C++98 as well as C++23.
- Datalog89 checks nonempty-plan component invariants and regression-tests an
  empty program, cached plan and subsequent rebuild. Empty fixture scans
  return without writing to a null index array. Tests stop before reading
  invalid plan introspection outputs. Cat89 optimization tests likewise
  check failed result retrieval before reading output objects.

Local GCC 14 strict C89 and C23 native suites and C++98/C++23 smoke
checks completed for the nine libraries not requiring unavailable SQLite
development headers. The final Datalog89 C89 test and GCC fanalyzer runs
also pass 30,000 differential cases and the new empty-plan regression.
Local sanitizer execution encounters a LeakSanitizer/ptrace environment
restriction; leak checking remains enabled in hosted CI. Hosted Clang,
MSVC, analyzer, adapter and sanitizer results still need confirmation.
These repairs do not constitute a complete CI acceptance, and the draft
migration is not ready to merge until applicable gates pass.

## Integration and security verification

The required workflow (`.github/workflows/required.yml`) always executes on
pull requests, merge queue candidates, main, tags and the daily schedule.
It verifies that every lib*89 directory is registered in the CI manifest and
selects changed libraries and transitive dependents using the checked-out
merge candidate and PR base SHA. Shared or unrecognized paths select everything.
Manual runs may select a library or all libraries. The individual library
workflows remain available for manual diagnosis; automatic checks are routed
through the aggregate workflow to avoid duplicate pushes and PR runs.
Protect main using the stable **Required CI gate** job check; it rejects all
non-success results except cat89 provider jobs skipped because cat89 was not
selected. A cancelled or absent aggregate check must not allow merging.
Repository rulesets, strict up-to-date branch protection and Dependabot alert
and security-update settings require GitHub administration; a workflow file
does not enable these settings by itself.

The Linux compiler matrix now explicitly runs debug (-O0), release (-O2)
and ASan/UBSan builds, the GCC analyzer and LTO modes, and extra GCC/C89
32-bit, coverage and Valgrind smoke modes. Valgrind mode instruments
the generated C and C++ header/link clients, existing C++ clients and explicitly
selected native unit, smoke and fault tests for each library. Native Valgrind
recipes are retained where provided; not every integration, stress or differential
invocation is replayed under Memcheck. The
coverage report records executed lines without imposing an arbitrary ratio.
MSVC default C mode (long long extension, no strict C89 claim) and C17 use
strict MSVC warnings and latest C++ mode for header/link smoke tests.
Configured libraries receive clang-format verification without rewriting source.

Security checks:

- CodeQL C/C++ manual build tracing uses security-extended in C89 and C23
  per selected library. The SARIF gate fails on any unsuppressed reported
  finding, malformed/missing reports or unsuccessful analysis. Uploads and
  alerts require GitHub code scanning availability. Optional provider builds
  need additional traced CodeQL configurations.
- OSV-Scanner scans the source tree on PRs, pushes to main/tags and daily.
  Vendored source detection is heuristic; current source-tree scanning does
  not automatically identify every C library or external version.
- Build actual native Linux release candidates; stage their production archives,
  generate per-library CycloneDX 1.5 SBOMs with artifact hashes, checked-out
  revision and sibling dependencies,
  and scan compiled artifacts with CVE Binary Tool. The SBOM archive is also
  checked with OSV-Scanner. An archive with no scanner-recognized signatures
  is not evidence that it contains no vulnerabilities. The candidate SBOM
  covers the standard Linux configuration, not optional provider SDKs or
  all compiler/runtime components. It must not be used as a claim about a
  different release artifact.
- Trivy image verification is exposed as a reusable/manual workflow for actual
  built or published image refs. There are no Dockerfiles/Containerfiles in the
  imported monorepo. The aggregate gate rejects the addition of a container
  recipe until it is explicitly integrated; no fictitious image is scanned.
- Dependabot configuration checks GitHub Actions daily once merged to main.
  C dependencies outside supported ecosystems require the explicit inventory
  and scanner checks above. Repository-administrator settings remain separate.

All newly added workflows are proposed merge gates, not verified passing
results. ABI comparisons still require approved baseline artifacts/versions
for each stable contract; the inherited ABI and external-symbol inventory
limitations remain. IWYU runs on the actual C89 compilation database; its packaged Clang version
and unsupported modes must be assessed before extending its coverage. Full-suite
Valgrind, optional provider analysis and
release-specific SBOM coverage require further library integration and review.
A scan reports only what the tool can identify; missing coverage must not be
presented as proof of absence of vulnerabilities.


## Phase three: regex and REPL imports

The owner explicitly approved publication of the pinned libre89 and librepl89
tracked trees. Their original repositories remain private. The public monorepo
at that stage contained twelve library directories. The imports manifest records the exact
pre-repair trees; it does not assert that every current directory matches its
original tree. The libre89 snapshot contains no separate LICENSE file.

- libre89: run the native regex, lexer, C emission (direct and table), derivative,
  private and C++ suites with and without the adjacent Unicode89 provider in the
  shared Linux matrix; run C++98 and C++23 generated-code clients in each
  configuration. Standard release artifacts and coverage reports cover the
  dependency-free variant. The optional Unicode configuration is exercised by
  CI but not shipped in the standard artifact/SBOM inventory. Optional external
  parser examples and third-party comparative benchmarks remain outside the
  imported dependency graph.
- librepl89: build Unicode89 first, then run the native REPL, terminal, session,
  geometry, allocation-fault and example tests. The native split/API/error
  convention gates run independently. MSVC checks public C and C++ headers only:
  the current implementation uses POSIX terminal APIs, so no Windows native
  archive/link/execution support is claimed. Linux retains full gates.
- PMR: restore the existing pmri batch acceptance test using adjacent librepl89.
  Changes to either REPL89 or its Unicode dependency select PMR checks as well.
  CI-only optional dependency edges do not alter default-archive SBOMs or MSVC
  build dependencies. Green's external executable/format policy is not vendored.
- Preserve the strict private symbol naming rule by renaming two internal regex
  functions from re89_private_* to re89_priv_* and emit declarations before
  exported generated-code definitions (required by -Wmissing-prototypes).
  Public headers and signatures remain unchanged.

## Standalone CI repair: diagnostics and verification

Follow-up to run 50403481339 (f4e020d): retain every existing gate and
all twelve library directories. No package/dependency management changes,
ABI redesign, public-name renames, or Green C enforcement.

- Repair checked output lifetimes, optimized test harness failure paths,
  clause-list size arithmetic and corrupt/empty SQLite rule handling.
  The grapheme conformance reader consumes marker/scalar pairs directly.
- Preserve established Cat89 extension namespaces with explicit checker
  mappings rather than renaming public declarations. Declare the actual
  public-header prerequisites and apply the two CI-generated formatter
  patches. Review subsequent formatter results for changed files.
- Narrow Unicode variable scope, eliminate redundant test diagnostic
  formatting buffers and declare direct includes where indicated by the
  downloaded IWYU report. Preserve intentional independent-header tests
  and test-hook prototypes. IWYU suggestions for generated data and glibc
  internal headers require separate review; never include private libc
  implementation headers merely to satisfy IWYU.
- Record full compiler/analyzer/IWYU transcripts and original return codes
  separately from gate results. No analyzer result is converted to success.
- CVE Binary Tool is pinned to upstream commit 205a3a9fa1b458a340289a563d260c65b223d85e (3.4.1 development revision, NVD JSON 2.0). Independently verified checkpoints feed the upstream native database builder. A readable SQLite database no more than 24h old, a matching SHA-256 receipt, successful quick integrity check, required nonempty advisory feeds and affected version ranges are required before offline scanning.

Local GCC 14 evidence: Cat89 and MCMC89 C89/C23 normal native suites;
Unicode89 C89/C23 GCC analyzer builds with 457598 unit checks, 20034
normalization rows, 766 grapheme rows and all 15 table comparisons;
String89 and PMR89 GCC C89/C23 LTO suites and artifact inspections.
Some sibling archives were reused during local runs; the remote matrix
must build the exact candidate from clean checkouts. The SQLite headers
and Clang/MSVC/Cppcheck/CTU/IWYU executables were unavailable locally.
The SQLite corrupt-rule regression and the remaining broader analyzer,
security and include-dependency findings require CI verification. Do
not merge the draft while any required check fails.

## Follow-up to run 50412013199

The run reported 312 successful jobs, 102 failed jobs, one cancelled,
one running, and one skipped in the Actions dashboard. The failure count
includes 84 static/include-analysis jobs and twelve downstream gates.
The fixes in this increment target independently reported correctness
issues and direct include ownership, not a relaxation of check severity.

- Retain the strict C89/C23, C++98/C++23, sanitizer, MSVC and all analysis
  matrices. Public APIs and inter-library dependency management remain
  unchanged. Test status/predicate checks that establish the validity
  of later pointer accesses fail immediately after reporting an error.
- Make direct include ownership explicit using the C89 IWYU reports.
  Map implementation-only libc termios and signal headers to their
  portable public owner. Do not copy libc private headers into sources.
  Synchronize generated Unicode source with its generator. Leave
  public-header removals and ambiguous multi-configuration proposals
  for further review.
- Use actual compiler float.h characteristics for Cppcheck's RNG
  platform check instead of suppressing preprocessor errors.
- Isolate vulnerability-data preparation from the candidate build and
  scan. The successful preparation job saves a verified cache before
  candidate work; the scanner restores the exact cache key and independently
  verifies freshness/integrity/feed coverage again before offline scanning.
  Missing, stale, invalid or failed preparation remains a hard gate failure.
  The scheduled required verification can seed the cache on main.
  A cold-start feed download still depends on upstream availability.
- Omit package installation only for supplementary jobs whose complete
  native test recipes already run in the required main matrix.

Local GCC 14 C89 and C23 native suites completed for eleven libraries;
SQLite development headers were unavailable for libdldb89. The CI
harness tests passed. Exact hosted clang-tidy, Cppcheck, CTU, IWYU,
MSVC, formatting, advisory preparation and the remaining semantic/style
findings require another CI run; the PR must remain draft.

The focused GCC analyzer rerun also diagnosed the exhaustive product
fixture's heap initialization. Zero-initialize its allocation, retain
explicit per-slot initialization before the constructor and verify that
the populated count equals the allocated count. The previously failing
strict GCC C89 -fanalyzer translation unit then compiled successfully;
the full analyzer suite still requires a clean rerun.

## Incremental CI: first implementation

The required gate and selection policy remain unchanged. The selector still
uses the merge candidate and PR base, with dependency closure. The dispatcher
now reports deterministic Git tracked-input fingerprints (including shared
files and the CI dependency closure). These are not validation receipts:
toolchain packages and hosted runner images are not fully pinned. No mandatory
check is skipped on the basis of these fingerprints.

The ordinary Linux GCC/Clang debug, release and sanitizer PR jobs may restore
ccache objects. The compiler wrapper retains its strict flags and logs the
actual compiler; only single-source compile-only invocations use ccache.
Linking and all tests still run. Cache entries are separated by architecture,
library, compiler, standard and mode, and stored only after successful jobs.
Missing cache entries fall back to compilation. Cache hit/miss statistics
appear in the job summary. Full non-PR verification (including nightly,
merge queue and release runs), analysis and coverage do not use this cache.

For ordinary PR library jobs, the package helper checks dpkg for all requested
packages before invoking apt. When all are installed, it reports their versions
and uses the hosted runner's copies; otherwise it runs apt update and installs
the requested packages. Non-PR events retain fresh installation.

Before enabling successful-result reuse, pin complete execution environments
and establish trusted validation provenance. A source fingerprint or Actions
cache hit cannot itself establish a successful validation. Security scanners
and the existing independently verified advisory database remain unchanged.

## Shared static-analysis build and provider compilation caches

For each library and C standard, clang-tidy, Cppcheck and CodeChecker CTU
consume one fresh native Clang build and its real compilation database.
The three analyzers remain independent steps with separate transcripts;
a failure in one does not prevent subsequent analyzers from running.
Any failed step fails the analysis job and its existing library/aggregate
gates. The CTU tool installation and aliases remain confined to the CTU
analysis phase. The combined per-standard artifact retains all three reports,
the original build transcript and compilation database.

The required workflow runs the common libcat89 GCC/C89 and Clang/C89
sanitizer verification through the extension workflow once, instead of
repeating those exact configurations in the game and optimization workflows.
The game OpenSpiel adapter, GCC rewrite benchmark, HiGHS, Z3 and both Boost
configurations still execute. Standalone manual workflows retain their
original complete matrices. The graph workflow retains its explicit C++
compiler configuration.

OpenSpiel and HiGHS PR builds may use an optional CMake compiler launcher
(ccache) with independent provider keys. Upstream checkout/install,
configuration, linking, installation and adapter tests still execute;
non-PR validation uses fresh compilation. Cached objects are not validation
receipts. No diagnostic suppression or successful-result reuse enters this
change. The security workflows retain their existing mandatory checks.

## Advisory prewarming and validation observations

The reusable advisory preparation workflow is also called by a standalone default-branch schedule every six hours. Prewarming refreshes databases older than 12 hours; the required security scan retains the maximum 24-hour age and complete NVD/OSV/GAD/REDHAT integrity checks. NVD uses JSON 2.0, with mandatory annual-feed coverage, hashes and current-year freshness checks. Seven independent feed jobs may reuse complete, digest-validated checkpoints younger than 12 hours. The pinned upstream database builder assembles all feeds and retrieves the KEV catalog. Optional PURL2CPE and EPSS data retain upstream failure behavior; mandatory feeds fail closed. No incomplete feed downloads or failed assembly publish a verified database. Candidate scans retain the exact-cache restore and freshness requirements. No NVD API key is needed for the mirror.

Portable Linux checks now record the source fingerprint, observed hosted
runner image, package inventory hash, compiler and tool executable hashes
and versions, job profile, checkout revision, run identity and actual
validation outcome. The small per-job artifacts are diagnostic only.
`validation_receipt.py compare` reports matching successful observations;
it does not authorize skipped validation. The observed environment is not
a fully closed execution environment, and artifacts from candidate code
are not a trust root. No mandatory check is skipped by this mechanism.

## OCI toolchain pilot

The portable Linux toolchain recipe builds against a registry-resolved
Ubuntu base digest, and its actual image is scanned using the same Trivy
severity and unfixed-vulnerability policy as the existing container scanner.
The required gate requires this build/scan on changes to the recipe or its
integration and on full verification runs. Unintegrated container recipes
still fail selection. The candidate image installs and upgrades packages
from the configured Ubuntu repositories before scanning; each required
image build refreshes the package layers rather than restoring an old
apt layer. The portable library compiler caches remain unchanged.
The scanner continues to report all severities, including unfixed findings.
The default-branch-only manual publish workflow can publish a scanned image
to the repository's GHCR package with a revision tag; use its resulting
immutable digest for subsequent equivalence testing. Existing hosted
runner checks are not replaced until the image is built, scanned, published
and its execution equivalence verified. No image is published from PRs.

## Toolchain execution-equivalence pilot

The image includes Just, SQLite development headers and the Clang 19
sanitizer runtime. Image verification additionally compiles, links and
runs C89 and C++98 smoke programs with ASAN and UBSAN using both GCC and
Clang inside a network-disabled non-root container. On a candidate
toolchain change the required image workflow compares four representative
native build profiles on the hosted runner and actual image, using separate
clean Git archives, no compiler cache and a network-disabled non-root
container. Both must pass the original build harness, and their normalized
compilation command inventories must agree. Logs remain available for both.
Image scanning and all other required gates remain in force. The scan, sanitizer smoke tests and
pilot are independent after a successful candidate build: a failed scan
still fails required verification, but the isolated smoke tests and pilot run to collect
comparison evidence. Publishing remains strictly dependent on a successful
scan and its uploaded report. A pilot result cannot authorize promotion.

After merge to protected main, manually publish the scanned image; the
publisher attests its exact OCI digest. The separate `Full portable toolchain
equivalence` manual workflow accepts only that digest, verifies the source
repository/ref and publisher workflow attestation, and compares all 132
portable configurations against the host. A complete successful matrix
produces an attested equivalence manifest with source fingerprints and
comparison artifact digests. No PR workflow attests success.

An equivalence manifest is evidence of this comparison, not a proof of
arbitrary future equivalence. Prior to activation, confirm default branch
protection, audit signer workflow changes and pin the approved image digest
and signer policy. The container strategy covers the portable Linux matrix;
other analysis, Windows, provider and security checks retain their original
execution, and result reuse remains disabled.

## Portable job sharding and artifact pipeline

The 12 native portable profiles per library execute in four shards, one per
compiler/standard pair. Each shard creates three independent clean worktrees
at the exact checkout revision and runs debug, release and ASAN/UBSAN modes.
Each mode retains its transcript, status, compilation database and observed
validation receipt; any failed or missing mode fails the shard. No validation
profile is omitted. The compiler cache is optional and its objects are not
validation receipts. Periodic, merge and release runs still compile fresh.

Candidate archive compilation and SBOM staging run in parallel with advisory
preparation. The binary scan requires both successful prerequisites and uses
the actual staged archives from the current workflow. The OSV SBOM scan runs
independently of advisory refresh failure to preserve findings; the required
gate still rejects all failures. No security scan accepts stale advisory data.

## Trusted portable result activation

On pull requests targeting main only, an administrator-controlled repository
variable CI_PORTABLE_REUSE_POLICY may pin the exact published image digest,
publisher_sha, equivalence_sha, manifest_sha256, main equivalence run_id and
expires_at (Unix seconds, no more than seven days). The workflow requires
exact source and signer revisions, successful recent main execution, a full
attested comparison manifest, and a fresh strict image vulnerability scan.
Only matching source fingerprints of successful portable profiles qualify.
All security scans and nonportable checks still run; nonmatching profiles
execute normally. Failed trust or scan verification fails the required gate
and runs fresh library checks. Non-PR events always run fresh verification.
The variable is not configured until the published image, complete main
comparison and protected-workflow review exist; no PR can self-attest.

### Advisory cold-start recovery

Cold refresh stages have individual bounded execution and do not recursively delete partial source trees. Warm runs restore and verify the exact database without reacquisition. All missing or invalid mandatory checkpoints fail the gate; no timeouts authorize a scan. Ubuntu package installation uses Ubuntu archive sources with bounded retries; full runs still refresh packages.

## CI stabilization handover (2026-12-22)

The latest warm full acceptance (Actions run 51017256255) completed in
17m 54s, versus 26m 12s at baseline, with all 44 portable shards (132
profiles), the candidate binary vulnerability scan and OSV SBOM scan passing.
The cold prewarm (50884675123) completed in 12m 05s, and subsequent warm
prewarms (50936446487, 50990322226) in 42s and 40s. The warm full runtime
is accepted as sufficiently close to the prior 15-minute performance target.
Network and hosted-runner scheduling introduce run-to-run variance.

The final stabilization corrects repository-root package installation in
libcat89 provider jobs. PRs request only missing packages after refreshing signed indexes; full runs
refresh the explicitly requested packages.
Download and configuration are separated, with bounded retries and alternate
official Ubuntu archive sources. No missing package or failed check is accepted.

Actual Git fixture tests cover leaf selection, transitive dependents,
cross-library moves, shared-input changes and conservative full selection.
A separate disposable draft PR against the migration branch measures a
single-library change without modifying library sources on the migration branch.
Keep that benchmark PR unmerged.

All source-level analyzer, formatting, MSVC and container security findings
remain mandatory and are deferred to library/content remediation. Trusted
portable validation reuse stays inactive until its reviewed, successful main
image and equivalence prerequisites exist. Future latency tuning is optional;
no quality gate may be weakened to achieve a timing target.
