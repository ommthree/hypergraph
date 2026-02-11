#pragma once

#include "Hyperedge.h"
#include <string>
#include <random>

namespace hypergraph {

// Expression evaluator for guards and update formulas
class ExpressionEvaluator {
public:
    // Parse and create a guard function from string
    // Supports: >, <, >=, <=, ==, !=, and, or, not
    // Example: "d > 2.0 and v > 1.2"
    static GuardFunction parse_guard(const std::string& expr);

    // Parse and create update function from formula
    // Supports: +, -, *, /, ^, sqrt, exp, log, sigmoid, clamp, gauss
    // Example: "0.3*d + 0.2*v + 0.1*tau + gauss(0, 0.05)"
    static UpdateFunction parse_formula(
        const std::string& var_name,
        const std::string& formula
    );

    // Parse multiple output formulas
    static UpdateFunction parse_formulas(
        const std::unordered_map<std::string, std::string>& formulas
    );

    // Helper: sigmoid function
    static double sigmoid(double x);
};

} // namespace hypergraph
