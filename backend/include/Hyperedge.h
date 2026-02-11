#pragma once

#include "Node.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <random>

namespace hypergraph {

// State is a map of variable names to values
using State = std::unordered_map<std::string, NodeValue>;

// Guard function: returns true if hyperedge is enabled
using GuardFunction = std::function<bool(const State&)>;

// Update function: returns new values for head variables (empty if didn't fire)
using UpdateFunction = std::function<State(const State&, std::mt19937&)>;

class Hyperedge {
public:
    Hyperedge(const std::string& name,
              const std::vector<std::string>& tail,
              const std::vector<std::string>& head,
              GuardFunction guard,
              UpdateFunction update);

    // Getters
    const std::string& name() const { return name_; }
    const std::vector<std::string>& tail() const { return tail_; }
    const std::vector<std::string>& head() const { return head_; }

    // Check if enabled
    bool is_enabled(const State& state) const;

    // Fire the hyperedge (returns empty state if didn't fire, e.g., Bernoulli=0)
    State fire(const State& state, std::mt19937& rng) const;

private:
    std::string name_;
    std::vector<std::string> tail_;
    std::vector<std::string> head_;
    GuardFunction guard_;
    UpdateFunction update_;
};

} // namespace hypergraph
