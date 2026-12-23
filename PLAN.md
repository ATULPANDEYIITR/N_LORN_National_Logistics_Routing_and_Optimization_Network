# N-LORN implementation plan

## Purpose

Build a dependable C++17 command-line logistics routing and scenario optimization tool. It will model a directed transport network, calculate least-weight routes, enforce edge capacity constraints, and allocate a batch of shipments against shared residual capacity.

## Definition of done

- [ ] Build reproducibly with CMake 3.20+ and a C++17 compiler.
- [ ] Provide a documented CLI for single-shipment routing and batch allocation.
- [ ] Load network and shipment data from validated CSV files.
- [ ] Support distance, travel-time, and transport-cost route objectives.
- [ ] Respect disabled links and per-link residual capacity.
- [ ] Allocate shipments deterministically by descending priority and reserve capacity for successful allocations.
- [ ] Handle malformed files, invalid numeric data, unknown nodes, and unreachable destinations with clear errors.
- [ ] Include automated unit and CLI integration tests without third-party runtime dependencies.
- [ ] Add CI for configure, build, and test.
- [ ] Document architecture, input formats, commands, limitations, and troubleshooting.
- [ ] Keep examples runnable and repository hygiene/security checks in place.
- [ ] Verify the final repository state and report any environment limitations honestly.

## Prioritized milestones

1. **Foundation and scope**: establish this plan, record baseline and preserve the original repository state.
2. **Routing core**: implement validated graph loading, deterministic shortest-path routing, and capacity reservation.
3. **Command-line workflows**: implement single-route and multi-shipment optimization commands with examples.
4. **Quality gates**: add unit/integration tests, compiler warnings, CTest, and GitHub Actions CI.
5. **Documentation and release readiness**: complete README, changelog, environment template, ignore rules, and progress log; verify the final state.

## Design decisions

- C++17 is the primary implementation language because the existing project is declared as a C++ CMake project.
- The tool remains dependency-free at runtime; CSV files and command-line options are sufficient for the current scope.
- The network is directed. Reverse travel must be represented by a separate CSV row.
- Batch shipments are processed by descending priority, then shipment identifier for deterministic tie-breaking.
- Route objective metrics are distance, travel time, or transport cost. Capacity is a hard constraint, not a weighted penalty.
- No hosted deployment is introduced because the project is a local command-line engine and no deployment target or credentials are configured.
