# N-LORN progress

## Current status

- Repository read/write access verified for the connected GitHub account.
- Default branch: `main`; branch protection is not enabled.
- Created `backup-before-agent` at the original `main` commit before making changes.
- The GitHub connection exposes Git-data writes but no tag-object creation action; the `backup-before-agent` tag could not be created.
- Original starter contained two commits and five files with no tests or CI workflow.
- A fresh `git clone` could not be completed locally because outbound DNS resolution for `github.com` is unavailable. Repository source was inspected through the connected GitHub API and published with Git-data operations.

## Decisions

- Primary runtime: C++17 with CMake.
- Scope: directed logistics network, shortest-path routing, hard capacity constraints, batch shipment allocation, CSV input, and optional CSV result export.
- No external runtime dependencies or hosted deployment added.
- GitHub Git-data APIs are used for commits because the local environment cannot reach GitHub.
- The initialization-only `main.py` and root `main.cpp` stubs were retired; `src/main.cpp` is the single compiled CLI entry point.

## Work completed

- Added a routing library with validated network loading, Dijkstra routing for distance/time/cost, inactive-link filtering, and capacity-aware route feasibility.
- Added all-or-nothing capacity reservations, including repeated-edge overbooking protection, and deterministic priority-based shipment allocation.
- Hardened CSV parsing to reject mismatched field counts, missing required columns, duplicate headers, control characters in identifiers, and invalid data.
- Added overflow checks for all route metrics and aggregate batch totals.
- Hardened capacity reservations to validate route node/edge continuity and repeated edge use before changing capacity.
- Moved priority sorting and capacity-aware shipment allocation into a reusable library API.
- Added CLI commands `route` and `optimize`, example CSV datasets, 10 unit-test scenarios, and 7 CTest targets including CLI integration checks.
- Corrected the optimize summary to count shipments from the returned allocation list rather than the moved-from input vector.
- Removed the fixed absolute epsilon from Dijkstra and capacity checks; added regression coverage for tiny metric differences and capacity limits.
- Hardened zero-edge route validation, empty-batch metric validation, and duplicate shipment-ID handling.
- Added optional allocation CSV export with one record per shipment, including unassigned outcomes, route details, all route metrics, and selected objective values.
- Added CSV output escaping, locale-independent round-trip-safe number formatting, write-error checks, and protection against replacing either input file.
- Added integration checks for assigned/unassigned exports, route identifiers containing commas and quotes, and input-file overwrite protection.
- Added CMake install support, compiler warnings, cross-platform GitHub Actions CI, README, changelog, `.env.example`, and expanded `.gitignore`.
- Added CI timeouts, cancellation of superseded runs, weekly Dependabot updates, and an immutable pin to the verified `actions/checkout` v7.0.1 commit.
- The initial core implementation passed GCC 14 and Clang 17 Release builds with 6/6 CTest targets each, plus 6/6 under AddressSanitizer/UndefinedBehaviorSanitizer. Those local results predate the latest allocator and report-export work.
- Earlier allocator-refactor commit passed Ubuntu build and all 6 CTest targets; Windows and macOS jobs were cancelled when a newer push superseded that run.

## Pending work and limitations

- The last observed GitHub Actions run was `51230792635` for commit `61ca10ff4a44d3272f7b0e118aeba6d7b62c3ee7`; Ubuntu, macOS, and Windows jobs were queued when last checked. Recheck the active workflow after report-export changes are published.
- Fresh clone verification remains blocked by local outbound DNS/network access to `github.com`.
- The `backup-before-agent` tag and a release tag could not be created because the available GitHub connection does not expose tag-object/ref creation. The backup branch preserves the original commit.
- No hosted deployment was attempted because N-LORN is a local CLI tool and no deployment target was supplied or needed.

## Next steps

Verify the report-export commit on GitHub, inspect all three CI jobs, and fix reported failures without weakening tests. Keep the clone and tag limitations visible if they remain blocked.
