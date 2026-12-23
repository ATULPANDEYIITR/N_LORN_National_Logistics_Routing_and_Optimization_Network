# N-LORN implementation plan

## Purpose

Build a dependable C++17 command-line logistics routing and scenario optimization tool. It models a directed transport network, calculates least-weight routes, enforces edge capacity constraints, and allocates a batch of shipments against shared residual capacity.

## Definition of done

- [x] Build reproducibly with CMake 3.20+ and a C++17 compiler.
- [x] Provide a documented CLI for single-shipment routing and batch allocation.
- [x] Load network and shipment data from validated CSV files.
- [x] Support distance, travel-time, and transport-cost route objectives.
- [x] Respect disabled links and per-link residual capacity, and validate route integrity before reservations.
- [x] Allocate shipments deterministically by descending priority and shipment-ID tie-break, validating batch input and reserving capacity for successful allocations through a reusable library API.
- [x] Handle malformed files, mismatched CSV record widths, control characters in identifiers, invalid numeric data, unknown nodes, unreachable destinations, and arithmetic overflow with clear errors.
- [x] Include automated unit and CLI integration tests without third-party runtime dependencies.
- [x] Add CI for configure, build, and test, with timeouts and superseded-run cancellation.
- [x] Standardize local and CI build commands with CMake presets and monitor GitHub Actions versions with Dependabot.
- [x] Document architecture, input formats, commands, limitations, and troubleshooting.
- [x] Keep examples runnable and repository hygiene/security checks in place.
- [ ] Verify final GitHub Actions status and cross-platform CI results.
- [ ] Complete a fresh clone/build/test using the README from an environment with GitHub network access.

## Prioritized milestones

1. **Foundation and scope**: complete. Plan recorded and original state preserved on a backup branch.
2. **Routing core**: complete. Validated graph loading, deterministic shortest paths, and capacity reservation are implemented.
3. **Command-line workflows**: complete. Single-route and multi-shipment commands and sample data are included.
4. **Quality gates**: complete locally. Unit/CLI tests, compiler warnings, CTest, and GitHub Actions CI are configured.
5. **Documentation and release readiness**: documentation is complete; remote CI and a fresh clone remain pending verification.

## Design decisions

- C++17 is the primary implementation language because the existing project is declared as a C++ CMake project.
- The tool remains dependency-free at runtime; CSV files and command-line options are sufficient for the current scope.
- The network is directed. Reverse travel must be represented by a separate CSV row.
- Batch shipments are processed by descending priority, then shipment identifier for deterministic tie-breaking.
- Route objective metrics are distance, travel time, or transport cost. Capacity is a hard constraint, not a weighted penalty.
- The batch allocator is a deterministic greedy heuristic, not a globally optimal multi-commodity flow solver.
- No hosted deployment is introduced because the project is a local command-line engine and no deployment target or credentials are configured.
