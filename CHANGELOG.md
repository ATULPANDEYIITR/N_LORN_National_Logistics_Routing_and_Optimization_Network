# Changelog

## Unreleased

- Reject CSV records whose field count differs from their header, and validate required columns when the header is read.
- Reject control characters in network and shipment identifiers.
- Detect overflow while calculating route metrics and batch totals.
- Expand regression coverage for malformed CSV, unsupported route metrics, invalid identifiers, and numeric overflow.


## 1.0.0 - 2026-12-23

- Replaced the initialization-only starter with a C++17 logistics routing engine.
- Added directed-network shortest paths using distance, travel time, or transport cost.
- Added active-link filtering, capacity checks, and residual-capacity reservations.
- Added deterministic priority-based batch shipment allocation.
- Added validated CSV loading, sample datasets, unit tests, CLI integration tests, and GitHub Actions CI.
- Added build, input-format, usage, architecture, install, and troubleshooting documentation.
