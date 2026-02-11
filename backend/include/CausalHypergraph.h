#pragma once

#include "Node.h"
#include "Hyperedge.h"
#include "Event.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <random>

namespace hypergraph {

struct SimulationStep {
    std::vector<std::string> enabled_edges;
    std::vector<std::string> fired_edges;
};

class CausalHypergraph {
public:
    explicit CausalHypergraph(unsigned int seed = 42);

    // Model building
    void add_node(const Node& node);
    void add_hyperedge(const Hyperedge& edge);

    // Simulation
    void reset();
    SimulationStep step();

    // State access
    const State& current_state() const { return current_state_; }
    void set_node_value(const std::string& name, const NodeValue& value);
    int current_time() const { return time_; }

    // Event log
    const std::vector<Event>& event_log() const { return event_log_; }

    // Provenance: which event last produced a variable
    int last_producer(const std::string& var_name) const;

    // Serialization (to be implemented)
    void load_from_json(const std::string& json_str);
    std::string to_json() const;

private:
    std::unordered_map<std::string, Node> nodes_;
    std::vector<Hyperedge> hyperedges_;
    std::vector<Event> event_log_;
    State current_state_;
    std::unordered_map<std::string, int> last_produced_by_;  // var -> event_id
    int time_;
    std::mt19937 rng_;
    unsigned int seed_;
};

} // namespace hypergraph
