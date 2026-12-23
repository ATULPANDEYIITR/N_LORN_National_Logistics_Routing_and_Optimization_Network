#include "n_lorn/routing.hpp"

#include "n_lorn/csv.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <initializer_list>
#include <functional>
#include <limits>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace nlorn {
namespace {

std::string edge_key(const std::string& from, const std::string& to) {
    return from + '\0' + to;
}

double parse_positive_number(const std::string& value,
                             const std::string& field_name,
                             bool allow_zero = false) {
    std::size_t consumed = 0;
    double parsed = 0.0;
    try {
        parsed = std::stod(value, &consumed);
    } catch (const std::exception&) {
        throw std::invalid_argument("invalid number for " + field_name + ": " + value);
    }

    if (consumed != value.size() || !std::isfinite(parsed) ||
        (allow_zero ? parsed < 0.0 : parsed <= 0.0)) {
        throw std::invalid_argument("invalid number for " + field_name + ": " + value);
    }
    return parsed;
}

int parse_priority(const std::string& value) {
    std::size_t consumed = 0;
    int parsed = 0;
    try {
        parsed = std::stoi(value, &consumed);
    } catch (const std::exception&) {
        throw std::invalid_argument("invalid shipment priority: " + value);
    }
    if (consumed != value.size() || parsed < 0) {
        throw std::invalid_argument("shipment priority must be a non-negative integer: " + value);
    }
    return parsed;
}

bool parse_active(const std::string& value) {
    std::string normalized = value;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                   [](unsigned char character) {
                       return static_cast<char>(std::tolower(character));
                   });
    if (normalized == "true" || normalized == "1") {
        return true;
    }
    if (normalized == "false" || normalized == "0") {
        return false;
    }
    throw std::invalid_argument("active must be true, false, 1, or 0: " + value);
}

std::unordered_map<std::string, std::size_t> make_header_index(
    const std::vector<std::string>& headers) {
    std::unordered_map<std::string, std::size_t> result;
    for (std::size_t index = 0; index < headers.size(); ++index) {
        if (headers[index].empty()) {
            throw std::invalid_argument("CSV header names must not be empty");
        }
        if (!result.emplace(headers[index], index).second) {
            throw std::invalid_argument("duplicate CSV header: " + headers[index]);
        }
    }
    return result;
}

std::size_t required_column(
    const std::unordered_map<std::string, std::size_t>& header_index,
    const std::string& name) {
    const auto found = header_index.find(name);
    if (found == header_index.end()) {
        throw std::invalid_argument("missing required CSV column: " + name);
    }
    return found->second;
}

std::string field_at(const std::vector<std::string>& fields,
                     std::size_t index,
                     const std::string& name) {
    if (index >= fields.size()) {
        throw std::invalid_argument("missing CSV value for column: " + name);
    }
    return fields[index];
}

bool is_blank(const std::string& value) {
    return trim(value).empty();
}

void validate_identifier(const std::string& value, const std::string& field_name) {
    if (value.empty()) {
        throw std::invalid_argument(field_name + " must not be empty");
    }
    for (const char raw_character : value) {
        const auto character = static_cast<unsigned char>(raw_character);
        if (std::iscntrl(character) != 0) {
            throw std::invalid_argument(field_name + " must not contain control characters");
        }
    }
}

void validate_record_field_count(const std::vector<std::string>& fields,
                                 std::size_t expected_count) {
    if (fields.size() != expected_count) {
        throw std::invalid_argument(
            "CSV record has " + std::to_string(fields.size()) +
            " fields; header defines " + std::to_string(expected_count));
    }
}

void validate_required_columns(
    const std::unordered_map<std::string, std::size_t>& header_index,
    const std::vector<std::string>& required_columns) {
    for (const std::string& column : required_columns) {
        static_cast<void>(required_column(header_index, column));
    }
}

void add_route_metric(double& total, double value, const std::string& metric_name_value) {
    const double updated = total + value;
    if (!std::isfinite(updated)) {
        throw std::overflow_error("route " + metric_name_value + " total overflowed");
    }
    total = updated;
}

}  // namespace

Metric parse_metric(const std::string& value) {
    if (value == "distance") {
        return Metric::Distance;
    }
    if (value == "time") {
        return Metric::Time;
    }
    if (value == "cost") {
        return Metric::Cost;
    }
    throw std::invalid_argument("weight must be one of: distance, time, cost");
}

std::string metric_name(Metric metric) {
    switch (metric) {
        case Metric::Distance:
            return "distance";
        case Metric::Time:
            return "time";
        case Metric::Cost:
            return "cost";
    }
    throw std::invalid_argument("unsupported route metric");
}

double Route::objective_value(Metric metric) const {
    switch (metric) {
        case Metric::Distance:
            return distance_km;
        case Metric::Time:
            return travel_time_min;
        case Metric::Cost:
            return cost_inr;
    }
    throw std::invalid_argument("unsupported route metric");
}

void Network::add_edge(Edge edge) {
    validate_identifier(edge.from, "edge origin");
    validate_identifier(edge.to, "edge destination");
    if (edge.from == edge.to) {
        throw std::invalid_argument("self-loop edges are not supported: " + edge.from);
    }

    const auto validate_positive = [](double value, const std::string& name) {
        if (!std::isfinite(value) || value <= 0.0) {
            throw std::invalid_argument(name + " must be a finite positive number");
        }
    };
    validate_positive(edge.distance_km, "distance_km");
    validate_positive(edge.travel_time_min, "travel_time_min");
    validate_positive(edge.cost_inr, "cost_inr");
    validate_positive(edge.capacity_kg, "capacity_kg");

    const std::string key = edge_key(edge.from, edge.to);
    if (!directed_edge_keys_.insert(key).second) {
        throw std::invalid_argument("duplicate directed edge: " + edge.from + " -> " + edge.to);
    }

    edge.remaining_capacity_kg = edge.capacity_kg;
    const std::size_t edge_index = edges_.size();
    nodes_.insert(edge.from);
    nodes_.insert(edge.to);
    adjacency_[edge.from].push_back(edge_index);
    edges_.push_back(std::move(edge));
}

std::optional<Route> Network::find_route(const std::string& origin,
                                         const std::string& destination,
                                         double load_kg,
                                         Metric metric) const {
    static_cast<void>(metric_name(metric));
    if (!std::isfinite(load_kg) || load_kg < 0.0) {
        throw std::invalid_argument("load_kg must be a finite non-negative number");
    }
    if (!contains_node(origin) || !contains_node(destination)) {
        return std::nullopt;
    }
    if (origin == destination) {
        Route route;
        route.nodes.push_back(origin);
        return route;
    }

    using QueueEntry = std::pair<double, std::string>;
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<QueueEntry>> frontier;
    std::unordered_map<std::string, double> best;
    std::unordered_map<std::string, std::size_t> previous_edge;

    best.emplace(origin, 0.0);
    frontier.emplace(0.0, origin);

    while (!frontier.empty()) {
        const auto current = frontier.top();
        frontier.pop();

        const auto known = best.find(current.second);
        if (known == best.end() || current.first > known->second) {
            continue;
        }
        if (current.second == destination) {
            break;
        }

        const auto adjacent = adjacency_.find(current.second);
        if (adjacent == adjacency_.end()) {
            continue;
        }

        for (const std::size_t edge_index : adjacent->second) {
            const Edge& edge = edges_[edge_index];
            if (!edge.active || edge.remaining_capacity_kg < load_kg) {
                continue;
            }

            double weight = 0.0;
            switch (metric) {
                case Metric::Distance:
                    weight = edge.distance_km;
                    break;
                case Metric::Time:
                    weight = edge.travel_time_min;
                    break;
                case Metric::Cost:
                    weight = edge.cost_inr;
                    break;
            }

            const double candidate = current.first + weight;
            if (!std::isfinite(candidate)) {
                continue;
            }
            const auto existing = best.find(edge.to);
            if (existing == best.end() || candidate < existing->second) {
                best[edge.to] = candidate;
                previous_edge[edge.to] = edge_index;
                frontier.emplace(candidate, edge.to);
            }
        }
    }

    if (best.find(destination) == best.end()) {
        return std::nullopt;
    }

    Route route;
    std::string node = destination;
    route.nodes.push_back(node);
    while (node != origin) {
        const auto previous = previous_edge.find(node);
        if (previous == previous_edge.end()) {
            throw std::logic_error("route reconstruction failed");
        }
        const std::size_t edge_index = previous->second;
        const Edge& edge = edges_[edge_index];
        route.edge_indices.push_back(edge_index);
        add_route_metric(route.distance_km, edge.distance_km, "distance");
        add_route_metric(route.travel_time_min, edge.travel_time_min, "travel-time");
        add_route_metric(route.cost_inr, edge.cost_inr, "cost");
        node = edge.from;
        route.nodes.push_back(node);
    }
    std::reverse(route.nodes.begin(), route.nodes.end());
    std::reverse(route.edge_indices.begin(), route.edge_indices.end());
    return route;
}

void Network::reserve_route(const Route& route, double load_kg) {
    if (!std::isfinite(load_kg) || load_kg < 0.0) {
        throw std::invalid_argument("load_kg must be a finite non-negative number");
    }

    if (route.nodes.empty()) {
        throw std::invalid_argument("route must contain at least one node");
    }
    if (!contains_node(route.nodes.front())) {
        throw std::invalid_argument("route origin does not exist in the network");
    }
    if (route.edge_indices.size() != route.nodes.size() - 1) {
        throw std::invalid_argument("route node and edge counts do not match");
    }

    std::unordered_map<std::size_t, double> demand_by_edge;
    for (std::size_t index = 0; index < route.edge_indices.size(); ++index) {
        const std::size_t edge_index = route.edge_indices[index];
        if (edge_index >= edges_.size()) {
            throw std::out_of_range("route contains an invalid edge index");
        }
        const Edge& edge = edges_[edge_index];
        if (edge.from != route.nodes[index] || edge.to != route.nodes[index + 1]) {
            throw std::invalid_argument("route edge does not connect its adjacent route nodes");
        }
        demand_by_edge[edge_index] += load_kg;
        if (!std::isfinite(demand_by_edge[edge_index])) {
            throw std::overflow_error("route reservation demand overflowed");
        }
    }

    for (const auto& reservation : demand_by_edge) {
        const Edge& edge = edges_[reservation.first];
        if (!edge.active || edge.remaining_capacity_kg < reservation.second) {
            throw std::runtime_error("route capacity changed before reservation");
        }
    }

    for (const auto& reservation : demand_by_edge) {
        Edge& edge = edges_[reservation.first];
        edge.remaining_capacity_kg =
            std::max(0.0, edge.remaining_capacity_kg - reservation.second);
    }
}

const std::vector<Edge>& Network::edges() const noexcept {
    return edges_;
}

bool Network::contains_node(const std::string& node) const noexcept {
    return nodes_.find(node) != nodes_.end();
}

std::vector<ShipmentAllocation> allocate_shipments(
    Network& network,
    std::vector<Shipment> shipments,
    Metric metric) {
    static_cast<void>(metric_name(metric));
    std::unordered_set<std::string> shipment_ids;
    for (const Shipment& shipment : shipments) {
        validate_identifier(shipment.id, "shipment_id");
        validate_identifier(shipment.origin, "shipment origin");
        validate_identifier(shipment.destination, "shipment destination");
        if (!std::isfinite(shipment.load_kg) || shipment.load_kg <= 0.0) {
            throw std::invalid_argument("shipment load must be a finite positive number");
        }
        if (shipment.priority < 0) {
            throw std::invalid_argument("shipment priority must be a non-negative integer");
        }
        if (!shipment_ids.insert(shipment.id).second) {
            throw std::invalid_argument("duplicate shipment_id: " + shipment.id);
        }
    }

    std::sort(shipments.begin(), shipments.end(),
              [](const Shipment& left, const Shipment& right) {
                  if (left.priority != right.priority) {
                      return left.priority > right.priority;
                  }
                  return left.id < right.id;
              });

    Network working_network = network;
    std::vector<ShipmentAllocation> allocations;
    allocations.reserve(shipments.size());
    for (Shipment& shipment : shipments) {
        std::optional<Route> route = working_network.find_route(
            shipment.origin, shipment.destination, shipment.load_kg, metric);
        if (route.has_value()) {
            working_network.reserve_route(*route, shipment.load_kg);
        }
        allocations.push_back({std::move(shipment), std::move(route)});
    }

    network = std::move(working_network);
    return allocations;
}

Network load_network_csv(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("cannot open network CSV: " + path);
    }

    std::string line;
    std::size_t line_number = 0;
    std::unordered_map<std::string, std::size_t> header_index;
    Network network;
    bool header_loaded = false;

    while (std::getline(input, line)) {
        ++line_number;
        if (is_blank(line)) {
            continue;
        }
        try {
            std::vector<std::string> fields = parse_csv_record(line);
            if (!header_loaded) {
                if (!fields.empty() && fields[0].size() >= 3 &&
                    fields[0].compare(0, 3, "\xEF\xBB\xBF") == 0) {
                    fields[0].erase(0, 3);
                }
                for (std::string& header : fields) {
                    header = trim(header);
                }
                header_index = make_header_index(fields);
                validate_required_columns(
                    header_index,
                    {"from", "to", "distance_km", "travel_time_min",
                     "cost_inr", "capacity_kg", "active"});
                header_loaded = true;
                continue;
            }

            validate_record_field_count(fields, header_index.size());
            const std::size_t from = required_column(header_index, "from");
            const std::size_t to = required_column(header_index, "to");
            const std::size_t distance = required_column(header_index, "distance_km");
            const std::size_t time = required_column(header_index, "travel_time_min");
            const std::size_t cost = required_column(header_index, "cost_inr");
            const std::size_t capacity = required_column(header_index, "capacity_kg");
            const std::size_t active = required_column(header_index, "active");

            Edge edge;
            edge.from = field_at(fields, from, "from");
            edge.to = field_at(fields, to, "to");
            edge.distance_km = parse_positive_number(field_at(fields, distance, "distance_km"), "distance_km");
            edge.travel_time_min = parse_positive_number(field_at(fields, time, "travel_time_min"), "travel_time_min");
            edge.cost_inr = parse_positive_number(field_at(fields, cost, "cost_inr"), "cost_inr");
            edge.capacity_kg = parse_positive_number(field_at(fields, capacity, "capacity_kg"), "capacity_kg");
            edge.active = parse_active(field_at(fields, active, "active"));
            network.add_edge(std::move(edge));
        } catch (const std::exception& error) {
            throw std::runtime_error(path + ":" + std::to_string(line_number) + ": " + error.what());
        }
    }

    if (input.bad()) {
        throw std::runtime_error("I/O error while reading network CSV: " + path);
    }
    if (!header_loaded) {
        throw std::runtime_error("network CSV is empty: " + path);
    }
    if (network.edges().empty()) {
        throw std::runtime_error("network CSV contains no edges: " + path);
    }
    return network;
}

std::vector<Shipment> load_shipments_csv(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("cannot open shipments CSV: " + path);
    }

    std::string line;
    std::size_t line_number = 0;
    std::unordered_map<std::string, std::size_t> header_index;
    std::unordered_set<std::string> shipment_ids;
    std::vector<Shipment> shipments;
    bool header_loaded = false;

    while (std::getline(input, line)) {
        ++line_number;
        if (is_blank(line)) {
            continue;
        }
        try {
            std::vector<std::string> fields = parse_csv_record(line);
            if (!header_loaded) {
                if (!fields.empty() && fields[0].size() >= 3 &&
                    fields[0].compare(0, 3, "\xEF\xBB\xBF") == 0) {
                    fields[0].erase(0, 3);
                }
                for (std::string& header : fields) {
                    header = trim(header);
                }
                header_index = make_header_index(fields);
                validate_required_columns(
                    header_index,
                    {"shipment_id", "origin", "destination", "load_kg", "priority"});
                header_loaded = true;
                continue;
            }

            validate_record_field_count(fields, header_index.size());
            const std::size_t id = required_column(header_index, "shipment_id");
            const std::size_t origin = required_column(header_index, "origin");
            const std::size_t destination = required_column(header_index, "destination");
            const std::size_t load = required_column(header_index, "load_kg");
            const std::size_t priority = required_column(header_index, "priority");

            Shipment shipment;
            shipment.id = field_at(fields, id, "shipment_id");
            shipment.origin = field_at(fields, origin, "origin");
            shipment.destination = field_at(fields, destination, "destination");
            shipment.load_kg = parse_positive_number(field_at(fields, load, "load_kg"), "load_kg");
            shipment.priority = parse_priority(field_at(fields, priority, "priority"));

            validate_identifier(shipment.id, "shipment_id");
            validate_identifier(shipment.origin, "shipment origin");
            validate_identifier(shipment.destination, "shipment destination");
            if (!shipment_ids.insert(shipment.id).second) {
                throw std::invalid_argument("duplicate shipment_id: " + shipment.id);
            }
            shipments.push_back(std::move(shipment));
        } catch (const std::exception& error) {
            throw std::runtime_error(path + ":" + std::to_string(line_number) + ": " + error.what());
        }
    }

    if (input.bad()) {
        throw std::runtime_error("I/O error while reading shipments CSV: " + path);
    }
    if (!header_loaded) {
        throw std::runtime_error("shipments CSV is empty: " + path);
    }
    if (shipments.empty()) {
        throw std::runtime_error("shipments CSV contains no shipments: " + path);
    }
    return shipments;
}

}  // namespace nlorn
