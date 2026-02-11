#include "CausalHypergraph.h"

namespace hypergraph {

CausalHypergraph::CausalHypergraph(unsigned int seed)
    : time_(0), rng_(seed), seed_(seed) {
}

void CausalHypergraph::add_node(const Node& node) {
    nodes_[node.name()] = node;
    current_state_[node.name()] = node.value();
    last_produced_by_[node.name()] = -1;  // -1 = exogenous/initial
}

void CausalHypergraph::add_hyperedge(const Hyperedge& edge) {
    hyperedges_.push_back(edge);
}

void CausalHypergraph::reset() {
    time_ = 0;
    event_log_.clear();
    rng_.seed(seed_);

    // Reset all nodes to initial values
    for (auto& [name, node] : nodes_) {
        current_state_[name] = node.value();
        last_produced_by_[name] = -1;
    }
}

SimulationStep CausalHypergraph::step() {
    SimulationStep result;

    // Check which edges are enabled
    for (const auto& edge : hyperedges_) {
        if (edge.is_enabled(current_state_)) {
            result.enabled_edges.push_back(edge.name());
        }
    }

    // Fire enabled edges (sequential policy)
    for (const auto& edge : hyperedges_) {
        if (edge.is_enabled(current_state_)) {
            State updates = edge.fire(current_state_, rng_);

            // If update returns non-empty, the edge fired
            if (!updates.empty()) {
                result.fired_edges.push_back(edge.name());

                // Create event
                int event_id = static_cast<int>(event_log_.size());
                Event event(event_id, edge.name(), time_);
                event.consumed = edge.tail();
                for (const auto& [var_name, value] : updates) {
                    event.produced.push_back(var_name);
                    event.values[var_name] = value;
                }
                event_log_.push_back(event);

                // Apply updates to state
                for (const auto& [var_name, value] : updates) {
                    current_state_[var_name] = value;
                    last_produced_by_[var_name] = event_id;

                    // Update node value
                    if (nodes_.count(var_name)) {
                        nodes_.at(var_name).set_value(value);
                    }
                }
            }
        }
    }

    time_++;
    return result;
}

void CausalHypergraph::set_node_value(const std::string& name, const NodeValue& value) {
    if (nodes_.count(name)) {
        current_state_[name] = value;
        nodes_.at(name).set_value(value);
        // Mark as exogenous update
        last_produced_by_[name] = -1;
    }
}

int CausalHypergraph::last_producer(const std::string& var_name) const {
    auto it = last_produced_by_.find(var_name);
    if (it != last_produced_by_.end()) {
        return it->second;
    }
    return -1;
}

void CausalHypergraph::load_from_json(const std::string& json_str) {
    // TODO: Implement JSON parsing with nlohmann/json
    (void)json_str;
}

std::string CausalHypergraph::to_json() const {
    // TODO: Implement JSON serialization
    return "{}";
}

} // namespace hypergraph
