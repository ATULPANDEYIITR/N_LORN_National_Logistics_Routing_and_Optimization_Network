#include "n_lorn/csv.hpp"
#include "n_lorn/routing.hpp"

#include <cmath>
#include <cstdio>
#include <exception>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool nearly_equal(double left, double right) {
    return std::abs(left - right) < 1e-8;
}

nlorn::Network make_network() {
    nlorn::Network network;
    network.add_edge({"A", "B", 2.0, 30.0, 8.0, 10.0, 0.0, true});
    network.add_edge({"B", "D", 2.0, 30.0, 8.0, 10.0, 0.0, true});
    network.add_edge({"A", "C", 3.0, 10.0, 3.0, 20.0, 0.0, true});
    network.add_edge({"C", "D", 3.0, 10.0, 3.0, 20.0, 0.0, true});
    network.add_edge({"A", "E", 1.0, 1.0, 1.0, 100.0, 0.0, false});
    network.add_edge({"E", "D", 1.0, 1.0, 1.0, 100.0, 0.0, true});
    return network;
}

void test_metric_selection() {
    const nlorn::Network network = make_network();
    const auto shortest = network.find_route("A", "D", 1.0, nlorn::Metric::Distance);
    const auto fastest = network.find_route("A", "D", 1.0, nlorn::Metric::Time);
    const auto cheapest = network.find_route("A", "D", 1.0, nlorn::Metric::Cost);

    require(shortest.has_value() && shortest->nodes == std::vector<std::string>({"A", "B", "D"}),
            "distance objective should select A-B-D");
    require(fastest.has_value() && fastest->nodes == std::vector<std::string>({"A", "C", "D"}),
            "time objective should select A-C-D");
    require(cheapest.has_value() && cheapest->nodes == std::vector<std::string>({"A", "C", "D"}),
            "cost objective should select A-C-D");
    require(nearly_equal(shortest->distance_km, 4.0), "distance total should be 4 km");
    require(nearly_equal(fastest->travel_time_min, 20.0), "time total should be 20 min");
    require(nearly_equal(cheapest->cost_inr, 6.0), "cost total should be INR 6");
}

void test_small_metric_precision_and_tiny_capacity() {
    nlorn::Network precision_network;
    precision_network.add_edge({"A", "B", 2.0e-10, 1.0, 1.0, 10.0, 0.0, true});
    precision_network.add_edge({"A", "C", 1.0e-10, 1.0, 1.0, 10.0, 0.0, true});
    precision_network.add_edge({"C", "B", 0.5e-10, 1.0, 1.0, 10.0, 0.0, true});

    const auto precise_route = precision_network.find_route(
        "A", "B", 1.0, nlorn::Metric::Distance);
    require(precise_route.has_value() &&
            precise_route->nodes == std::vector<std::string>({"A", "C", "B"}),
            "routing must preserve improvements smaller than one nanounit");

    nlorn::Network capacity_network;
    capacity_network.add_edge({"X", "Y", 1.0, 1.0, 1.0, 1.0e-9, 0.0, true});
    require(!capacity_network.find_route(
                "X", "Y", 1.5e-9, nlorn::Metric::Distance).has_value(),
            "routing must not accept a load above a very small link capacity");

    const auto exact_fit = capacity_network.find_route(
        "X", "Y", 1.0e-9, nlorn::Metric::Distance);
    require(exact_fit.has_value(), "routing should accept a load equal to exact residual capacity");
    capacity_network.reserve_route(*exact_fit, 1.0e-9);
    require(!capacity_network.find_route(
                "X", "Y", 1.0e-12, nlorn::Metric::Distance).has_value(),
            "exact reservation should leave no positive residual capacity");
}

void test_capacity_and_reservation() {
    nlorn::Network network = make_network();
    const auto first = network.find_route("A", "D", 6.0, nlorn::Metric::Distance);
    require(first.has_value() && first->nodes == std::vector<std::string>({"A", "B", "D"}),
            "first load should use the short path");
    network.reserve_route(*first, 6.0);

    const auto second = network.find_route("A", "D", 5.0, nlorn::Metric::Distance);
    require(second.has_value() && second->nodes == std::vector<std::string>({"A", "C", "D"}),
            "remaining capacity should force the alternate path");
    require(nearly_equal(network.edges()[0].remaining_capacity_kg, 4.0),
            "reservation should reduce the first edge capacity");
}

void test_unreachable_and_zero_length_route() {
    const nlorn::Network network = make_network();
    require(!network.find_route("A", "E", 1.0, nlorn::Metric::Distance).has_value(),
            "inactive edges must not be used");
    require(!network.find_route("A", "UNKNOWN", 1.0, nlorn::Metric::Distance).has_value(),
            "unknown destination should be unreachable");
    const auto local = network.find_route("A", "A", 0.0, nlorn::Metric::Distance);
    require(local.has_value() && local->nodes == std::vector<std::string>({"A"}),
            "same-node route should be an empty trip");
    require(nearly_equal(local->distance_km, 0.0), "same-node route should have zero distance");
}

void test_invalid_edges_and_loads() {
    nlorn::Network network;
    network.add_edge({"A", "B", 1.0, 1.0, 1.0, 10.0, 0.0, true});

    bool duplicate_rejected = false;
    try {
        network.add_edge({"A", "B", 2.0, 2.0, 2.0, 10.0, 0.0, true});
    } catch (const std::invalid_argument&) {
        duplicate_rejected = true;
    }
    require(duplicate_rejected, "duplicate directed edges must be rejected");

    bool negative_load_rejected = false;
    try {
        static_cast<void>(network.find_route("A", "B", -1.0, nlorn::Metric::Distance));
    } catch (const std::invalid_argument&) {
        negative_load_rejected = true;
    }
    require(negative_load_rejected, "negative loads must be rejected");

    bool invalid_metric_rejected = false;
    try {
        static_cast<void>(network.find_route("A", "B", 1.0, static_cast<nlorn::Metric>(99)));
    } catch (const std::invalid_argument&) {
        invalid_metric_rejected = true;
    }
    require(invalid_metric_rejected, "unsupported route metrics must be rejected");

    bool invalid_identifier_rejected = false;
    try {
        network.add_edge({"bad\nnode", "C", 1.0, 1.0, 1.0, 10.0, 0.0, true});
    } catch (const std::invalid_argument&) {
        invalid_identifier_rejected = true;
    }
    require(invalid_identifier_rejected, "control characters in node identifiers must be rejected");
}

void test_reservation_is_atomic() {
    nlorn::Network network = make_network();
    const auto first = network.find_route("A", "D", 6.0, nlorn::Metric::Distance);
    require(first.has_value(), "first route should exist");
    network.reserve_route(*first, 6.0);

    nlorn::Route invalid_reservation;
    invalid_reservation.nodes = {"A", "B", "D"};
    invalid_reservation.edge_indices = {0, 1};
    bool rejected = false;
    try {
        network.reserve_route(invalid_reservation, 5.0);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    require(rejected, "reservation exceeding one edge capacity must be rejected");
    require(nearly_equal(network.edges()[2].remaining_capacity_kg, 20.0),
            "failed reservation must not partially consume earlier edges");

    nlorn::Network duplicate_network;
    duplicate_network.add_edge({"A", "B", 1.0, 1.0, 1.0, 10.0, 0.0, true});
    duplicate_network.add_edge({"B", "A", 1.0, 1.0, 1.0, 10.0, 0.0, true});
    nlorn::Route repeated_edge;
    repeated_edge.nodes = {"A", "B", "A", "B"};
    repeated_edge.edge_indices = {0, 1, 0};
    rejected = false;
    try {
        duplicate_network.reserve_route(repeated_edge, 6.0);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    require(rejected, "repeated edge use must be counted before capacity reservation");
    require(nearly_equal(duplicate_network.edges()[0].remaining_capacity_kg, 10.0),
            "rejected repeated-edge reservation must leave capacity unchanged");

    nlorn::Network malformed_network = make_network();
    nlorn::Route malformed_route;
    malformed_route.nodes = {"A", "D"};
    malformed_route.edge_indices = {0};
    bool malformed_rejected = false;
    try {
        malformed_network.reserve_route(malformed_route, 1.0);
    } catch (const std::invalid_argument&) {
        malformed_rejected = true;
    }
    require(malformed_rejected, "route edges must connect the supplied node sequence");
    require(nearly_equal(malformed_network.edges()[0].remaining_capacity_kg, 10.0),
            "malformed routes must not consume capacity");

    nlorn::Route unknown_local_route;
    unknown_local_route.nodes = {"UNKNOWN"};
    malformed_rejected = false;
    try {
        malformed_network.reserve_route(unknown_local_route, 1.0);
    } catch (const std::invalid_argument&) {
        malformed_rejected = true;
    }
    require(malformed_rejected, "a zero-edge route must start at a node in the network");
}

void test_invalid_csv_records() {
    bool unterminated_rejected = false;
    try {
        static_cast<void>(nlorn::parse_csv_record("first,\"unterminated"));
    } catch (const std::invalid_argument&) {
        unterminated_rejected = true;
    }
    require(unterminated_rejected, "unterminated CSV quotes must be rejected");

    const std::string path = "invalid_network_test.csv";
    {
        std::ofstream output(path);
        output << "from,to,distance_km,travel_time_min,cost_inr,capacity_kg,active\n";
        output << "A,B,-1,10,10,100,true\n";
    }
    bool invalid_number_rejected = false;
    try {
        static_cast<void>(nlorn::load_network_csv(path));
    } catch (const std::runtime_error&) {
        invalid_number_rejected = true;
    }
    std::remove(path.c_str());
    require(invalid_number_rejected, "negative CSV distances must be rejected");

    {
        std::ofstream output(path);
        output << "from,to,distance_km,travel_time_min,cost_inr,capacity_kg,active\n";
        output << "A,B,1,10,10,100,true,unexpected\n";
    }
    bool extra_field_rejected = false;
    try {
        static_cast<void>(nlorn::load_network_csv(path));
    } catch (const std::runtime_error&) {
        extra_field_rejected = true;
    }
    std::remove(path.c_str());
    require(extra_field_rejected, "CSV records with extra values must be rejected");
}

void test_batch_allocation() {
    nlorn::Network network = nlorn::load_network_csv("examples/network.csv");
    const std::vector<nlorn::Shipment> shipments =
        nlorn::load_shipments_csv("examples/shipments.csv");
    const std::vector<nlorn::ShipmentAllocation> allocations =
        nlorn::allocate_shipments(network, shipments, nlorn::Metric::Distance);

    require(allocations.size() == 4, "batch allocation should return one result per shipment");
    require(allocations[0].shipment.id == "NLR-001" &&
            allocations[1].shipment.id == "NLR-002" &&
            allocations[2].shipment.id == "NLR-003" &&
            allocations[3].shipment.id == "NLR-004",
            "batch allocation should process priority in descending order");
    require(allocations[0].route.has_value() &&
            allocations[1].route.has_value() &&
            allocations[2].route.has_value() &&
            !allocations[3].route.has_value(),
            "shared capacity should assign three sample shipments and leave the fourth unassigned");

    nlorn::Network tie_network;
    tie_network.add_edge({"X", "Y", 1.0, 1.0, 1.0, 10.0, 0.0, true});
    std::vector<nlorn::Shipment> tied_shipments = {
        {"Z-02", "X", "Y", 3.0, 4},
        {"A-01", "X", "Y", 3.0, 4}
    };
    const auto tied_allocations = nlorn::allocate_shipments(
        tie_network, tied_shipments, nlorn::Metric::Distance);
    require(tied_allocations[0].shipment.id == "A-01" &&
            tied_allocations[1].shipment.id == "Z-02",
            "equal-priority shipments should use shipment ID as the deterministic tie-breaker");

    std::vector<nlorn::Shipment> invalid_shipments = {
        {"BAD-LOAD", "X", "Y", 0.0, 1}
    };
    bool invalid_load_rejected = false;
    try {
        static_cast<void>(nlorn::allocate_shipments(
            tie_network, invalid_shipments, nlorn::Metric::Distance));
    } catch (const std::invalid_argument&) {
        invalid_load_rejected = true;
    }
    require(invalid_load_rejected, "batch allocation must reject zero shipment loads");

    std::vector<nlorn::Shipment> duplicate_shipments = {
        {"DUP", "X", "Y", 1.0, 2},
        {"DUP", "X", "Y", 1.0, 1}
    };
    bool duplicate_rejected = false;
    try {
        static_cast<void>(nlorn::allocate_shipments(
            tie_network, duplicate_shipments, nlorn::Metric::Distance));
    } catch (const std::invalid_argument&) {
        duplicate_rejected = true;
    }
    require(duplicate_rejected, "batch allocation must reject duplicate shipment IDs");

    bool invalid_metric_rejected = false;
    try {
        static_cast<void>(nlorn::allocate_shipments(
            tie_network, {}, static_cast<nlorn::Metric>(99)));
    } catch (const std::invalid_argument&) {
        invalid_metric_rejected = true;
    }
    require(invalid_metric_rejected, "batch allocation must reject unsupported metrics even when empty");

    nlorn::Network atomic_network;
    const double huge_time = std::numeric_limits<double>::max();
    atomic_network.add_edge({"A", "B", 1.0, huge_time, 1.0, 10.0, 0.0, true});
    atomic_network.add_edge({"B", "C", 1.0, huge_time, 1.0, 10.0, 0.0, true});
    std::vector<nlorn::Shipment> overflow_shipments = {
        {"FIRST", "A", "B", 1.0, 2},
        {"OVERFLOW", "A", "C", 1.0, 1}
    };
    bool batch_failure_rejected = false;
    try {
        static_cast<void>(nlorn::allocate_shipments(
            atomic_network, overflow_shipments, nlorn::Metric::Distance));
    } catch (const std::overflow_error&) {
        batch_failure_rejected = true;
    }
    require(batch_failure_rejected, "batch allocation must report route-metric overflow");
    require(nearly_equal(atomic_network.edges()[0].remaining_capacity_kg, 10.0),
            "failed batch allocation must not leave partial capacity reservations");
}

void test_route_metric_overflow() {
    nlorn::Network network;
    const double huge = std::numeric_limits<double>::max();
    network.add_edge({"A", "B", 1.0, huge, 1.0, 10.0, 0.0, true});
    network.add_edge({"B", "C", 1.0, huge, 1.0, 10.0, 0.0, true});

    bool overflow_rejected = false;
    try {
        static_cast<void>(network.find_route("A", "C", 1.0, nlorn::Metric::Distance));
    } catch (const std::overflow_error&) {
        overflow_rejected = true;
    }
    require(overflow_rejected, "overflow in a non-objective route metric must be rejected");
}

void test_csv_inputs() {
    const nlorn::Network network = nlorn::load_network_csv("examples/network.csv");
    const std::vector<nlorn::Shipment> shipments = nlorn::load_shipments_csv("examples/shipments.csv");
    require(network.edges().size() == 12, "example network should contain 12 edges");
    require(shipments.size() == 4, "example file should contain four shipments");
    require(shipments.front().id == "NLR-001", "shipment identifier should be parsed");

    const std::vector<std::string> quoted = nlorn::parse_csv_record("alpha,\"Beta, East\",\"quote \"\"inside\"\"\"");
    require(quoted.size() == 3 && quoted[1] == "Beta, East" && quoted[2] == "quote \"inside\"",
            "quoted CSV values should preserve commas and escaped quotes");
}

}  // namespace

int main() {
    try {
        test_metric_selection();
        test_small_metric_precision_and_tiny_capacity();
        test_capacity_and_reservation();
        test_unreachable_and_zero_length_route();
        test_invalid_edges_and_loads();
        test_reservation_is_atomic();
        test_invalid_csv_records();
        test_batch_allocation();
        test_route_metric_overflow();
        test_csv_inputs();
        std::cout << "All N-LORN unit tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << '\n';
        return 1;
    }
}
