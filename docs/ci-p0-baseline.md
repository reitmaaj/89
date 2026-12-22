# P0 static-analysis baseline and initial triage

Baseline: 2026-12-19, [required CI run 50533735227](https://github.com/reitmaaj/89/actions/runs/50533735227), branch `migration/import-libraries`, commit `0f44525b44c248ff1263b1592b9642780e2ed7a8`. This record concerns P0 CodeChecker/Clang Static Analyzer CTU triage only. It does not declare CI green or establish an analyzer waiver.

## P0.1 — Evidence and normalization

- All 22 per-library static-analysis archives (11 libraries × two C standards) downloaded and verified against GitHub's published SHA-256 digests.
- CodeChecker 6.29.3 (`6b68dd8fe6d5c8d66c7df0649aae1abc11d88dfe`); Clang 19 and Clang++ 19 compiler drivers; actual build compilation database; `--analyzers clangsa --ctu --enable-all --jobs 2`. C++98/C++23 entries also occur in the compilation databases.
- Every recorded build command returned zero. CodeChecker returned zero for three jobs and two for nineteen. All 22 clang-tidy and Cppcheck steps returned one; their diagnostics require separate triage, not dismissal.
- The archives contain 507 analyzer result plists per mode. CodeChecker's status summaries record 697 available compilation commands, 507 analyzed and 112 missing clangsa results per mode. No failed-analyze count appeared in these final summaries. Reconcile this coverage discrepancy before claiming complete translation-unit coverage: the baseline captures emitted findings, not proof of exhaustive analysis.
- Count every plist diagnostic as a raw occurrence and reconcile counts with the CodeChecker parse report. For distinct findings, deduplicate by repository-relative diagnostic source file, checker, analyzer-provided issue hash and source coordinates at this fixed revision. Compare identical fingerprints across C89 and C23. Retain the issue hash plus coordinates rather than merging separate sites with equal content hashes. Do not equate reports with independently established defects.

| Library | C89 raw | C23 raw | P0 distinct | P0 high | Intentional tests | Unresolved | C23 buffer reports |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| libcat89 | 69 | 3093 | 57 | 52 | 0 | 57 | 3024 |
| libdatalog89 | 0 | 582 | 0 | 0 | 0 | 0 | 582 |
| libdlq89 | 1 | 21 | 1 | 1 | 0 | 1 | 20 |
| libdlx89 | 2 | 356 | 2 | 0 | 2 | 0 | 354 |
| libjson89 | 9 | 74 | 9 | 4 | 2 | 7 | 65 |
| libmcmc89 | 1 | 165 | 1 | 1 | 0 | 1 | 164 |
| libpmr89 | 0 | 37 | 0 | 0 | 0 | 0 | 37 |
| libre89 | 1 | 118 | 1 | 1 | 0 | 1 | 117 |
| librepl89 | 0 | 73 | 0 | 0 | 0 | 0 | 73 |
| libstring89 | 4 | 41 | 4 | 2 | 2 | 2 | 37 |
| libunicode89 | 4 | 20 | 2 | 0 | 2 | 0 | 16 |
| **Total** | **91** | **4580** | **77** | **61** | **8** | **69** | **4489** |

The 91 C89 occurrences comprise 73 high, 17 medium and one low report; deduplication reduces those to 61 high, 15 medium and one low. Every one of the 77 distinct C89 fingerprints occurs in C23 as well. C23 adds 4489 distinct medium-level buffer-handling recommendations. Scope those to P2, without waiver or suppression.

## P0.2 — Initial dispositions

| Disposition | Distinct findings |
| --- | ---: |
| Confirmed defect | 0 |
| Incomplete defensive contract | 0 |
| Intentional negative test | 8 |
| Demonstrated analyzer false positive | 0 |
| Unresolved pending evidence | 69 |
| **Total** | **77** |

Source review of the unchanged library source trees confirms that all eight distinct EnumCastOutOfRange reports concern tests specifically checking fallback behavior with out-of-range enum values. These reports correspond to intentional negative test cases, not demonstrated production defects; retain the tests and do not suppress the checker globally.

All other P0 findings remain unresolved. By severity they comprise 61 high, seven medium and one low. The high-priority group includes 47 reports whose diagnostic locations fall outside test and example/benchmark paths, two in examples/benchmarks and twelve in tests. Location classification alone does not establish a defect or false positive.

Next: review high-priority reports one by one against actual contracts and reachable control flow, recording evidence before changing any disposition. Address confirmed defects and incomplete contracts in small commits with regression tests and C89/C23, C++ compatibility, sanitizer and analysis results. Keep unresolved reports visible. Verify the analyzer coverage discrepancy before the final acceptance run. Do not change public APIs or introduce blanket suppression solely to obtain a green check.

This version-controlled summary intentionally records aggregates rather than a source-location or diagnostic-trace index. Original report details remain in their corresponding CI artifacts. No code, workflow, dependency or visibility change forms part of P0.1–P0.2.

## Evidence manifest

Artifact name, GitHub artifact ID, SHA-256:

| Artifact | ID | SHA-256 |
| --- | ---: | --- |
| libcat89-static-analysis-c23 | 17328688027 | `f06f1d609a650e8524d335b5a20d825f0d42f194b7e092aaf42e6be1f166553c` |
| libcat89-static-analysis-c89 | 17329036476 | `be34daf648e38d60a9cbbdcbe625cb8cc140e858b84fcac506b018b7db0820b3` |
| libdatalog89-static-analysis-c23 | 17328574356 | `71230d20699dc9309d633128297067eae0df3e5d0f7b980b6c3e155d52e0705b` |
| libdatalog89-static-analysis-c89 | 17328589480 | `d84868662cb09b758be597a8a83e0f53320620730f7f4353e598d597992d8a4e` |
| libdlq89-static-analysis-c23 | 17328532868 | `93f1e73cbefc2702ef486f612ecc1a4543dc1cbf118990871f444fff706842cb` |
| libdlq89-static-analysis-c89 | 17327818734 | `2a32ab64ad55f74d9c18e3274208410a8a47e69950bb1d03d05334cce0f9f08b` |
| libdlx89-static-analysis-c23 | 17328064071 | `a06bed9317527646ed699c331ac52e5d9330271363bed999aced263eccf26d52` |
| libdlx89-static-analysis-c89 | 17328402430 | `0c48ac8cdf23cd5e68d67215e58e58c73ea8d2849350e33f4f4551a88995e01c` |
| libjson89-static-analysis-c23 | 17328227313 | `cac90ff3e1c65a22b70e2961bbdf035c44146990aa578a5b7aab39a3a5be261d` |
| libjson89-static-analysis-c89 | 17328457847 | `f211105fe823c0cd8b56df5d58109d4fc223794c1eee6cb26c6a864acd86fec4` |
| libmcmc89-static-analysis-c23 | 17328771298 | `d891f34c3038091ded3060efba284ac8aae341f6bc1101ceef55c771b273bd13` |
| libmcmc89-static-analysis-c89 | 17328756741 | `38766ef7e5cb9190d10fd0baa295786dd6a98228a02675fb02ebea73bacceba1` |
| libpmr89-static-analysis-c23 | 17327624571 | `9c7b77976ef0786582bf639c23733b716f01d8a14b95f83987df8154433c7c6f` |
| libpmr89-static-analysis-c89 | 17328538003 | `f76689d78410ba6222fc48f0db4638fc66db0a907a4151f9e494b7b909713bb1` |
| libre89-static-analysis-c23 | 17328422411 | `5c57915855f99c42161f27095d18677dad300c3ad7db109e281c55342530dadb` |
| libre89-static-analysis-c89 | 17328114854 | `54af0aa26b34a6832e6d44f46f674712e7d519f0f3499687b77815edf0bfecbb` |
| librepl89-static-analysis-c23 | 17328164300 | `4cd803f2b7fb23ea2a274d527c446d599a109a23fc80bf1e1d01032921cb99bf` |
| librepl89-static-analysis-c89 | 17328767259 | `d842d168b41199cff5e994a8143434cb76149d2eab26dbe98bb80a651e39a9ed` |
| libstring89-static-analysis-c23 | 17329060397 | `c4b187ac0492c04fa29460d2a3b075f68234103d234b97dfd95d4604596fe8ad` |
| libstring89-static-analysis-c89 | 17327804602 | `769f404927bc7909556cc32ad0c05c78197e722065c959a0fe95cbf877ea8473` |
| libunicode89-static-analysis-c23 | 17328288455 | `36e0aef36388e57fa181eaae3d8b109260882a90961c3032fe59cadcb48edad0` |
| libunicode89-static-analysis-c89 | 17328034822 | `fcd9fa9ac6d964e1741cc415f0b840a3ddb109bddc04ab4153805488b0bf0649` |

## P0.3 — First maintenance increment (2026-12-22)

Reconciled the P0 baseline against the verified libcat89 C89 artifact from required CI run 51017256255 (artifact 17528913485). It again contains 69 occurrences and 57 distinct findings. The branch advanced from the baseline audit commit without modifications under library directories.

This increment strengthens three categorical construction unit suites with fail-fast fixture assertions, checked iteration and operation statuses, and explicit consistency checks. GCC 14.2 strict C89/C23 syntax and linked execution passed for all three suites in both modes using a reconstructed source subset. Combined ASan/UBSan execution also passed all six combinations; LeakSanitizer could not execute under the local ptrace restriction. Hosted sanitizer and CI policies remain unchanged.

The increment does not claim resolution of production reports or any decrease in report totals until a subsequent analyzer run establishes it. Clang and comprehensive hosted verification remain pending. No changes to production code, dependencies or CI infrastructure.

## P0.3.2 — Production maintenance (2026-12-22)

Standardized result-initialization and status handling for enumeration operations and simplified universal-object uniqueness tracking. Added a capability-contract scenario and ordinary finite-fixture tests, and strengthened existing universal-object tests. The new contract assertion failed with the original implementation and passes with the correction. No public signature or dependency changed.

Local reconstructed source subset: GCC 14.2 strict C89/C23, five linked suites per mode, all passed. Combined ASan/UBSan: ten executions passed (local leak checking unavailable due to ptrace restriction, as recorded above). GCC -fanalyzer completed without diagnostics for both modified production translation units in both standards. C++98/C++23 header and linkage smoke checks passed against both C language modes.

Hosted CI, Clang and CodeChecker CTU results still require verification. These corrections establish specific contract improvements but do not yet justify closing any individual baseline analyzer finding or claiming a lower report count. No CI configuration change.
