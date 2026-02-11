#include "Hyperedge.h"

namespace hypergraph {

Hyperedge::Hyperedge(const std::string& name,
                     const std::vector<std::string>& tail,
                     const std::vector<std::string>& head,
                     GuardFunction guard,
                     UpdateFunction update)
    : name_(name), tail_(tail), head_(head), guard_(guard), update_(update) {
}

bool Hyperedge::is_enabled(const State& state) const {
    return guard_(state);
}

State Hyperedge::fire(const State& state, std::mt19937& rng) const {
    return update_(state, rng);
}

} // namespace hypergraph
