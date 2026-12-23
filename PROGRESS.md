# N-LORN progress

## Current status

- Repository read/write/admin access verified for the connected GitHub account.
- Default branch: `main`; branch protection is not enabled.
- Created `backup-before-agent` at the original `main` commit before making changes.
- The GitHub connector exposes branch creation and Git data writes but no tag-object creation action; the requested `backup-before-agent` tag could not be created through this connection.
- Repository baseline: two commits, five files, no docs folder, CI workflow, tests, issues, or pull requests.
- Baseline CMake build and C++ starter execution passed locally; Python starter execution passed; no automated tests existed.
- A fresh `git clone` could not be completed from the local execution environment because outbound DNS resolution for `github.com` is unavailable. Repository source was inspected through the connected GitHub repository API and locally reconstructed for builds/tests.

## Decisions

- Primary runtime: C++17 with CMake.
- Scope: directed logistics network, shortest-path routing, hard capacity constraints, batch shipment allocation, CSV input.
- No external runtime dependencies or hosted deployment added.
- Use GitHub Git-data APIs for atomic commits because the local environment cannot reach GitHub.
- Retire the initialization-only `main.py` and root `main.cpp` stubs; `src/main.cpp` is the single compiled CLI entry point.

## Work completed

- Initial repository assessment and baseline validation.
- Backup branch created and implementation plan committed.
- Added a routing library with validated network loading, Dijkstra routing for distance/time/cost, inactive-link filtering, and capacity-aware route feasibility.
- Added all-or-nothing capacity reservations, including repeated-edge overbooking protection, and deterministic priority-based shipment allocation.
- Hardened CSV parsing to reject records with mismatched field counts, validate all required headers immediately, and reject control characters in node and shipment identifiers.
- Added overflow checks for all route metrics and aggregate batch totals.
- Hardened capacity reservations to validate route node/edge continuity, count repeated edge usage before applying reservations, and detect file I/O failures.
- Expanded unit regression scenarios to cover malformed CSV widths, identifier validation, unsupported metrics, and route metric overflow.
- Moved priority sorting and capacity-aware batch allocation into a reusable library API; the CLI now delegates shipment allocation to the core routing layer.
- Added direct batch-allocation tests for priority ordering, deterministic ID tie-breaking, residual capacity, invalid loads, and all-or-nothing capacity updates when an allocation fails.
- Improved the route CLI to print the selected objective value and units; the route integration test now checks the expected distance objective output.
- Removed the fixed absolute epsilon from Dijkstra and capacity checks. Added regression coverage for sub-nanounit route improvements and over-capacity loads on tiny links.
- Hardened library edge cases by requiring zero-edge routes to reference a known node and validating objective metrics for empty batches; added duplicate-ID batch validation tests.
- Added CLI commands `route` and `optimize`, example CSV datasets, and 10 unit-test scenarios plus 5 CLI checks (6 CTest targets total).
- Added CMake install support, compiler warnings, cross-platform GitHub Actions CI, README, changelog, `.env.example`, and expanded `.gitignore`.
- Added CI timeouts, cancellation of superseded runs, weekly Dependabot updates, and an immutable pin to the verified `actions/checkout` v7.0.1 commit. CI uses each platform's native CMake generator to avoid locking Windows to a Unix-only generator or vice versa.
- The initial core implementation passed GCC 14 and Clang 17 Release builds with 6/6 CTest targets each, plus 6/6 under AddressSanitizer/UndefinedBehaviorSanitizer. These results predate the latest batch-allocator refactor; its expanded suite is awaiting the current GitHub Actions run.
- CMake install smoke test passed and the installed executable displayed help.
- Staged-diff whitespace validation and a scan for common credential/private-key patterns passed before the implementation commit.

## Pending work and limitations

- The allocator-refactor commit passed the Ubuntu build and all 6 CTest targets. Windows and macOS jobs were cancelled when a newer push superseded that run. The latest main commit's three-platform workflow is pending; verify all matrix jobs after the latest CLI-output change.
- An earlier CI attempt failed before compilation because a CMake preset lacked a generator; that preset was removed and platform-native CMake commands restored.
- Fresh clone verification is blocked by local outbound DNS/network access to `github.com`; the repository API was used to inspect and publish source instead.
- The `backup-before-agent` tag and a release tag could not be created because the available GitHub connection does not expose tag-object/ref creation. The backup branch does preserve the original commit.
- No hosted deployment was attempted because N-LORN is a local CLI tool and no deployment target was supplied or needed.

## Next steps

Verify the final GitHub tree, workflow run, and commit status. Reconcile any CI failure without weakening tests. Mark the project complete only after available remote checks are green; keep the clone/tag limitations visible if they remain blocked.
