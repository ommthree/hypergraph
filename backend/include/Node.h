#pragma once

#include <string>
#include <variant>

namespace hypergraph {

enum class NodeType {
    FLOAT,
    BOOL,
    CATEGORICAL
};

// Value can be float, bool, or string (for categorical)
using NodeValue = std::variant<double, bool, std::string>;

class Node {
public:
    Node(const std::string& name, NodeType type, NodeValue initial_value);

    // Getters
    const std::string& name() const { return name_; }
    NodeType type() const { return type_; }
    const NodeValue& value() const { return value_; }

    // Setters
    void set_value(const NodeValue& value);

    // Optional metadata
    void set_bounds(double min, double max);
    void set_units(const std::string& units) { units_ = units; }
    void set_description(const std::string& desc) { description_ = desc; }

    const std::string& units() const { return units_; }
    const std::string& description() const { return description_; }
    bool has_bounds() const { return has_bounds_; }
    double min_bound() const { return min_bound_; }
    double max_bound() const { return max_bound_; }

private:
    std::string name_;
    NodeType type_;
    NodeValue value_;

    // Optional metadata
    bool has_bounds_ = false;
    double min_bound_ = 0.0;
    double max_bound_ = 0.0;
    std::string units_;
    std::string description_;
};

} // namespace hypergraph
