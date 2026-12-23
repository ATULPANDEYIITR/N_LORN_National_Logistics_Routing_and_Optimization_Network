# Changelog

## Unreleased

- Add an optional batch-allocation CSV report with assignment status, route details, all metrics, and the selected objective value.
- Escape report values according to CSV quoting rules and use locale-independent, round-trip-safe numeric formatting.
- Prevent a report path from replacing either input file and report file-creation or write failures clearly.
- Fix the batch summary denominator to use the returned allocation count after the shipment input vector is moved.
- Add CLI integration coverage for assigned and unassigned rows, quoted route identifiers, and input-file overwrite protection.
- Use platform-native CMake generators in CI so Unix Makefiles and Windows Visual Studio builds remain compatible.
- Add workflow timeouts and cancel superseded CI runs on the same branch.
- Pin `actions/checkout` to the verified immutable v7.0.1 commit, which uses the current Node.js 24 runtime.
- Enable weekly Dependabot updates for GitHub Actions dependencies.
- Reject CSV records whose field count differs from their header, and validate required columns when the header is read.
- Reject control characters in network and shipment identifiers.
- Detect overflow while calculating route metrics and batch totals.
- Verify route node/edge continuity before reserving capacity, and report CSV read I/O failures.
- Move priority sorting and capacity-aware shipment allocation into a reusable, validated routing-library API.
- Apply batch residual-capacity changes only after the complete allocation succeeds, preventing partial state changes on failure.
- Print the numeric value and unit of the selected single-route optimization objective, and assert the route output in CTest.
- Remove the fixed absolute routing/capacity tolerance that could obscure small metric improvements or admit loads above very small link capacities.
- Reject fabricated zero-edge routes whose origin is not in the network, and validate batch metrics even for empty input.
- Expand regression coverage for malformed CSV, unsupported metrics, invalid identifiers, numeric overflow, malformed route reservations, repeated-edge overbooking, and batch-allocation ordering.

## 1.0.0 - 2026-12-23

- Replaced the initialization-only starter with a C++17 logistics routing engine.
- Added directed-network shortest paths using distance, travel time, or transport cost.
- Added active-link filtering, capacity checks, and residual-capacity reservations.
- Added deterministic priority-based batch shipment allocation.
- Added validated CSV loading, sample datasets, unit tests, CLI integration tests, and GitHub Actions CI.
- Added build, input-format, usage, architecture, install, and troubleshooting documentation.
