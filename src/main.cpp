#include "n_lorn/routing.hpp"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

struct Options {
    nlorn::Metric metric{nlorn::Metric::Distance};
    double load_kg{0.0};
};

void print_usage(std::ostream& output) {
    output << "N-LORN: National Logistics Routing and Optimization Network\n\n"
           << "Usage:\n"
           << "  n_lorn route <network.csv> <origin> <destination> [--weight distance|time|cost] [--load-kg N]\n"
           << "  n_lorn optimize <network.csv> <shipments.csv> [--weight distance|time|cost]\n"
           << "  n_lorn --help\n\n"
           << "The network is directed. Add a separate CSV row for reverse travel.\n"
           << "Shipment allocation reserves link capacity in descending priority order.\n";
}

Options parse_options(int argc, char* argv[], int first_option, bool allow_load) {
    Options options;
    std::unordered_set<std::string> seen;

    for (int index = first_option; index < argc; ++index) {
        const std::string name = argv[index];
        if (name != "--weight" && name != "--load-kg") {
            throw std::invalid_argument("unknown option: " + name);
        }
        if (name == "--load-kg" && !allow_load) {
            throw std::invalid_argument("--load-kg is only valid for the route command");
        }
        if (!seen.insert(name).second) {
            throw std::invalid_argument("option specified more than once: " + name);
        }
        if (index + 1 >= argc) {
            throw std::invalid_argument("missing value for option: " + name);
        }

        const std::string value = argv[++index];
        if (name == "--weight") {
            options.metric = nlorn::parse_metric(value);
        } else {
            std::size_t consumed = 0;
            try {
                options.load_kg = std::stod(value, &consumed);
            } catch (const std::exception&) {
                throw std::invalid_argument("--load-kg must be a finite non-negative number");
            }
            if (consumed != value.size() || !std::isfinite(options.load_kg) || options.load_kg < 0.0) {
                throw std::invalid_argument("--load-kg must be a finite non-negative number");
            }
        }
    }
    return options;
}

void print_route(const nlorn::Route& route, double load_kg,
                 nlorn::Metric metric) {
    std::cout << "Route: ";
    for (std::size_t index = 0; index < route.nodes.size(); ++index) {
        if (index != 0) {
            std::cout << " -> ";
        }
        std::cout << route.nodes[index];
    }
    std::cout << "\nDistance: " << route.distance_km << " km"
              << "\nTravel time: " << route.travel_time_min << " min"
              << "\nTransport cost: INR " << route.cost_inr
              << "\nLoad: " << load_kg << " kg"
              << "\nObjective (" << nlorn::metric_name(metric) << "): "
              << route.objective_value(metric);
    switch (metric) {
        case nlorn::Metric::Distance:
            std::cout << " km";
            break;
        case nlorn::Metric::Time:
            std::cout << " min";
            break;
        case nlorn::Metric::Cost:
            std::cout << " INR";
            break;
    }
    std::cout << '\n';
}

int run_route(int argc, char* argv[]) {
    if (argc < 5) {
        throw std::invalid_argument("route requires a network file, origin, and destination");
    }
    const Options options = parse_options(argc, argv, 5, true);
    const nlorn::Network network = nlorn::load_network_csv(argv[2]);
    const auto route = network.find_route(argv[3], argv[4], options.load_kg, options.metric);
    if (!route.has_value()) {
        std::cout << "No feasible route from " << argv[3] << " to " << argv[4]
                  << " for load " << options.load_kg << " kg.\n";
        return 3;
    }

    std::cout << std::fixed << std::setprecision(2);
    print_route(*route, options.load_kg, options.metric);
    return 0;
}

int run_optimize(int argc, char* argv[]) {
    if (argc < 4) {
        throw std::invalid_argument("optimize requires a network file and shipments file");
    }
    const Options options = parse_options(argc, argv, 4, false);
    nlorn::Network network = nlorn::load_network_csv(argv[2]);
    std::vector<nlorn::Shipment> shipments = nlorn::load_shipments_csv(argv[3]);

    const std::vector<nlorn::ShipmentAllocation> allocations =
        nlorn::allocate_shipments(network, std::move(shipments), options.metric);

    std::size_t assigned = 0;
    double total_distance = 0.0;
    double total_time = 0.0;
    double total_cost = 0.0;

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Shipment allocation (priority descending; objective: "
              << nlorn::metric_name(options.metric) << ")\n";

    for (const nlorn::ShipmentAllocation& allocation : allocations) {
        const nlorn::Shipment& shipment = allocation.shipment;
        if (!allocation.route.has_value()) {
            std::cout << "[UNASSIGNED] " << shipment.id << " | priority=" << shipment.priority
                      << " | no feasible path with " << shipment.load_kg << " kg remaining capacity\n";
            continue;
        }

        const nlorn::Route& route = *allocation.route;
        const double updated_distance = total_distance + route.distance_km;
        const double updated_time = total_time + route.travel_time_min;
        const double updated_cost = total_cost + route.cost_inr;
        if (!std::isfinite(updated_distance) || !std::isfinite(updated_time) ||
            !std::isfinite(updated_cost)) {
            throw std::overflow_error("batch shipment totals overflowed");
        }

        ++assigned;
        total_distance = updated_distance;
        total_time = updated_time;
        total_cost = updated_cost;

        std::cout << "[ASSIGNED] " << shipment.id << " | priority=" << shipment.priority
                  << " | load=" << shipment.load_kg << " kg | route=";
        for (std::size_t index = 0; index < route.nodes.size(); ++index) {
            if (index != 0) {
                std::cout << " -> ";
            }
            std::cout << route.nodes[index];
        }
        std::cout << " | distance=" << route.distance_km << " km"
                  << " | time=" << route.travel_time_min << " min"
                  << " | cost=INR " << route.cost_inr << '\n';
    }
    std::cout << "\nSummary: " << assigned << "/" << shipments.size() << " shipments assigned"
              << "\nTotal route distance: " << total_distance << " km"
              << "\nTotal travel time: " << total_time << " min"
              << "\nTotal transport cost: INR " << total_cost << '\n';
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc == 1 || std::string(argv[1]) == "--help" ||
            std::string(argv[1]) == "help") {
            print_usage(std::cout);
            return 0;
        }

        const std::string command = argv[1];
        if (command == "route") {
            return run_route(argc, argv);
        }
        if (command == "optimize") {
            return run_optimize(argc, argv);
        }

        print_usage(std::cerr);
        throw std::invalid_argument("unknown command: " + command);
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 2;
    }
}
