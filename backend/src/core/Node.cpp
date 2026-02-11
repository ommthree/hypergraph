#include "Node.h"
#include <stdexcept>

namespace hypergraph {

Node::Node(const std::string& name, NodeType type, NodeValue initial_value)
    : name_(name), type_(type), value_(initial_value) {
}

void Node::set_value(const NodeValue& value) {
    // TODO: Add type checking
    value_ = value;

    // TODO: Add bounds checking for float types
}

void Node::set_bounds(double min, double max) {
    if (type_ != NodeType::FLOAT) {
        throw std::runtime_error("Bounds can only be set for float nodes");
    }
    has_bounds_ = true;
    min_bound_ = min;
    max_bound_ = max;
}

} // namespace hypergraph
