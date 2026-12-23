#ifndef N_LORN_ROUTING_HPP
#define N_LORN_ROUTING_HPP

#include <cstddef>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace nlorn {

enum class Metric {
    Distance,
    Time,
    Cost,
};

Metric parse_metric(const std::string& value);
std::string metric_name(Metric metric);

struct Edge {
    std::string from;
    std::string to;
    double distance_km{0.0};
    double travel_time_min{0.0};
    double cost_inr{0.0};
    double capacity_kg{0.0};
    double remaining_capacity_kg{0.0};
    bool active{true};
};

struct Route {
    std::vector<std::string> nodes;
    std::vector<std::size_t> edge_indices;
    double distance_km{0.0};
    double travel_time_min{0.0};
    double cost_inr{0.0};

    double objective_value(Metric metric) const;
};

struct Shipment {
    std::string id;
    std::string origin;
    std::string destination;
    double load_kg{0.0};
    int priority{0};
};

class Network {
public:
    void add_edge(Edge edge);
    std::optional<Route> find_route(const std::string& origin,
                                    const std::string& destination,
                                    double load_kg,
                                    Metric metric) const;
    void reserve_route(const Route& route, double load_kg);
    const std::vector<Edge>& edges() const noexcept;
    bool contains_node(const std::string& node) const noexcept;

private:
    std::vector<Edge> edges_;
    std::unordered_map<std::string, std::vector<std::size_t>> adjacency_;
    std::unordered_set<std::string> nodes_;
    std::unordered_set<std::string> directed_edge_keys_;
};

struct ShipmentAllocation {
    Shipment shipment;
    std::optional<Route> route;
};

std::vector<ShipmentAllocation> allocate_shipments(
    Network& network,
    std::vector<Shipment> shipments,
    Metric metric);

Network load_network_csv(const std::string& path);
std::vector<Shipment> load_shipments_csv(const std::string& path);

}  // namespace nlorn

#endif  // N_LORN_ROUTING_HPP
