# N-LORN: National Logistics Routing and Optimization Network

N-LORN is a dependency-free C++17 command-line engine for route planning over a directed logistics network and priority-based shipment allocation under link-capacity constraints.

## Features

- Shortest-path routing using distance, travel time, or transport cost as the optimization objective.
- Hard constraints for inactive links and available link capacity.
- Batch shipment allocation in descending priority order, with shipment ID as a deterministic tie-breaker.
- Capacity reservation after each successful allocation so later shipments use residual capacity.
- Optional CSV allocation reports with assigned and unassigned outcomes, routes, all route metrics, and the selected objective value.
- CSV input validation, quoted-field parsing, duplicate detection, and actionable file/line error messages.
- Unit and CLI integration tests through CTest.
- CMake build with C++17 and compiler warnings enabled.

N-LORN is a planning and simulation tool. Its greedy batch allocator is deterministic but is not a globally optimal multi-commodity flow solver. It does not model live traffic, time-dependent travel, vehicle fleets, time windows, toll changes, emissions, or real-world dispatch authorization.

## Requirements

- CMake 3.20 or newer
- A C++17 compiler (GCC 10+, Clang 10+, or a recent MSVC toolchain recommended)
- No third-party runtime libraries

## Build and test

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

For a multi-configuration generator such as Visual Studio, use its Release configuration:

```powershell
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

The executable is `build/n_lorn` on Linux/macOS and `build/Release/n_lorn.exe` with a typical Visual Studio generator.

## Usage

Show available commands:

```bash
./build/n_lorn --help
```

Find a route from Delhi to Mumbai minimizing distance, subject to a shipment load of 1,200 kg:

```bash
./build/n_lorn route examples/network.csv Delhi Mumbai --weight distance --load-kg 1200
```

Choose the fastest or least expensive route by changing the objective:

```bash
./build/n_lorn route examples/network.csv Delhi Mumbai --weight time --load-kg 1200
./build/n_lorn route examples/network.csv Delhi Mumbai --weight cost --load-kg 1200
```

Allocate a batch of shipments while reserving link capacity after each assignment:

```bash
./build/n_lorn optimize examples/network.csv examples/shipments.csv --weight distance
```

Save the complete allocation to a CSV file:

```bash
./build/n_lorn optimize examples/network.csv examples/shipments.csv --weight distance --output reports/allocations.csv
```

The report includes one row per shipment, including shipments that could not be assigned. Columns include shipment identifiers, priority, origin and destination, load, assignment status, route, distance, travel time, transport cost, selected objective, and its numeric value. Text fields are escaped using CSV quoting rules. The report path must not refer to either input file, and the parent directory must already exist.

The single-route command prints the selected objective's numeric value and unit along with all three route metrics. The batch command reports each assigned or unassigned shipment and the totals for assigned trips. An unassigned shipment is an expected optimization outcome when no currently feasible path remains; it does not make the command fail.

## Input data

### Network CSV

Required columns (header names are case-sensitive):

| Column | Meaning | Validation |
|---|---|---|
| `from` | Origin node identifier | Non-empty |
| `to` | Destination node identifier | Non-empty and different from `from` |
| `distance_km` | Link distance in kilometres | Finite and greater than zero |
| `travel_time_min` | Link travel time in minutes | Finite and greater than zero |
| `cost_inr` | Link cost in INR | Finite and greater than zero |
| `capacity_kg` | Maximum reservable load on the link | Finite and greater than zero |
| `active` | Whether the link can be used | `true`, `false`, `1`, or `0` |

Each row represents one directed edge. To permit travel in both directions, include a separate row for the reverse direction. Duplicate directed edges are rejected. Every data row must contain exactly as many fields as the header, even when the header includes extra application-specific columns. Identifiers cannot contain ASCII control characters. The CSV reader accepts quoted fields, commas inside quotes, and escaped quotes; records must fit on one physical line.

### Shipments CSV

Required columns:

| Column | Meaning | Validation |
|---|---|---|
| `shipment_id` | Unique shipment identifier | Non-empty and unique |
| `origin` | Origin node | Non-empty and present in the network for a route to exist |
| `destination` | Destination node | Non-empty and present in the network for a route to exist |
| `load_kg` | Shipment load | Finite and greater than zero |
| `priority` | Allocation priority | Non-negative integer; higher values are allocated first |

The optimizer sorts by priority descending, then shipment ID ascending. It reserves the full shipment load on every edge in its selected route. It does not split shipments across paths.

Example data is provided in `examples/network.csv` and `examples/shipments.csv`.

## Route objective and capacity semantics

`--weight distance`, `--weight time`, and `--weight cost` select the edge metric minimized by Dijkstra's algorithm. The other two metrics are still reported for the resulting route. Link capacity and active status are hard feasibility conditions; they are not included as soft penalties in the objective. Capacity comparisons use strict numeric bounds so the engine never treats an over-capacity load as feasible because of a fixed absolute floating-point tolerance.

For a single route, `--load-kg` defaults to `0`. For batch optimization, each shipment's `load_kg` is checked against each link's current remaining capacity. Successful reservations are applied before processing the next shipment. The reservation API verifies that the route origin exists in the network and every edge connects the corresponding adjacent nodes; capacity checks complete before any capacity is changed. Batch allocation runs against a working network copy and applies the resulting residual capacities only after the full batch completes successfully. Route metrics and batch totals are checked for numeric overflow.

## Architecture

```text
include/n_lorn/       Public routing and CSV interfaces
src/csv.cpp           CSV trimming and quoted-record parser
src/routing.cpp       Network validation, shortest path, batch allocation, reservations, CSV loading
src/main.cpp          Command-line interface and CSV allocation report
tests/                Unit and CLI integration tests
examples/             Sample network and shipment data
.github/workflows/    Continuous integration
```

## Configuration

No environment variables or secrets are required. `.env.example` is included as an explicit no-configuration template; runtime inputs are supplied as command-line arguments and CSV files.

## Install and deployment

Install the compiled executable into the selected CMake install prefix:

```bash
cmake --install build --prefix "$HOME/.local"
```

N-LORN is a local command-line program; this repository does not include a hosted service, cloud deployment, or external production integration. No paid infrastructure is required.

## Exit codes

- `0`: command completed. Batch optimization may include unassigned shipments.
- `2`: invalid arguments, invalid input data, or another execution error.
- `3`: the single-route command found no feasible path.

## Troubleshooting

- **CMake version error:** install CMake 3.20 or newer and rerun configuration.
- **Compiler error:** confirm that the selected compiler supports C++17.
- **Cannot open CSV:** run the command from the repository root or pass an absolute file path.
- **Cannot write report:** check that its parent directory exists and that it is not the same file as either input.
- **Missing CSV column:** compare the header against the required column names above.
- **No feasible route:** check node spelling, directed edge direction, `active` flags, and residual capacity. Add reverse edges where reverse travel is allowed.
- **Shipment unassigned during optimization:** earlier higher-priority shipments may have reserved the available links. Check priorities and link capacities.

## Development

Run the full CTest suite after every change:

```bash
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The project uses only the C++ standard library and CMake; tests do not fetch third-party packages.
