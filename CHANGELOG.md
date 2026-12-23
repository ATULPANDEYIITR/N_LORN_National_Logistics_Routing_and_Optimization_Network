# Changelog

## Unreleased

- Add a shared CMake Release configure/build/test preset for consistent local and CI commands.
- Add workflow timeouts and cancel superseded CI runs on the same branch.
- Enable weekly Dependabot updates for GitHub Actions dependencies.
- Reject CSV records whose field count differs from their header, and validate required columns when the header is read.
- Reject control characters in network and shipment identifiers.
- Detect overflow while calculating route metrics and batch totals.
- Verify the supplied route's node/edge sequence before reserving capacity, and report CSV read I/O failures.
- Expand regression coverage to include malformed route reservations and repeated-edge overbooking. for malformed CSV, unsupported route metrics, invalid identifiers, and numeric overflow.


## 1.0.0 - 2026-12-23

- Replaced the initialization-only starter with a C++17 logistics routing engine.
- Added directed-network shortest paths using distance, travel time, or transport cost.
- Added active-link filtering, capacity checks, and residual-capacity reservations.
- Added deterministic priority-based batch shipment allocation.
- Added validated CSV loading, sample datasets, unit tests, CLI integration tests, and GitHub Actions CI.
- Added build, input-format, usage, architecture, install, and troubleshooting documentation.
