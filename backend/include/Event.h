#pragma once

#include "Node.h"
#include <string>
#include <vector>
#include <unordered_map>

namespace hypergraph {

struct Event {
    int id;
    std::string edge_name;
    int time;
    std::vector<std::string> consumed;  // tail variable names
    std::vector<std::string> produced;  // head variable names
    std::unordered_map<std::string, NodeValue> values;  // produced values

    Event(int id, const std::string& edge_name, int time);
};

} // namespace hypergraph
