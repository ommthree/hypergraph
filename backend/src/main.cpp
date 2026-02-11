#include "CausalHypergraph.h"
#include "ExpressionEvaluator.h"
#include <iostream>
#include <cmath>

using namespace hypergraph;

// Helper to create simple flood model (hardcoded for now)
CausalHypergraph create_flood_model() {
    CausalHypergraph model(42);

    // Add nodes
    Node d("d", NodeType::FLOAT, 0.5);
    d.set_units("m");
    d.set_description("Flood depth");
    model.add_node(d);

    Node v("v", NodeType::FLOAT, 0.4);
    v.set_units("m/s");
    v.set_description("Velocity");
    model.add_node(v);

    Node tau("tau", NodeType::FLOAT, 0.5);
    tau.set_units("h");
    tau.set_description("Duration");
    model.add_node(tau);

    Node s("s", NodeType::FLOAT, 0.0);
    s.set_description("Scour proxy");
    model.add_node(s);

    Node sigma("sigma", NodeType::FLOAT, 0.0);
    sigma.set_description("Degradation index");
    model.add_node(sigma);

    Node P_fail("P_fail", NodeType::BOOL, false);
    P_fail.set_description("Substation failure");
    model.add_node(P_fail);

    Node Lambda("Lambda", NodeType::BOOL, false);
    Lambda.set_description("Systemic loss");
    model.add_node(Lambda);

    // H1: Hydrodynamic loading
    GuardFunction guard_H1 = [](const State& state) {
        double d_val = std::get<double>(state.at("d"));
        double v_val = std::get<double>(state.at("v"));
        double tau_val = std::get<double>(state.at("tau"));
        return d_val > 2.0 && v_val > 1.2 && tau_val > 4.0;
    };

    UpdateFunction update_H1 = [](const State& state, std::mt19937& rng) {
        double d_val = std::get<double>(state.at("d"));
        double v_val = std::get<double>(state.at("v"));
        double tau_val = std::get<double>(state.at("tau"));

        std::normal_distribution<double> noise(0.0, 0.05);
        double s_val = 0.3 * d_val + 0.2 * v_val + 0.1 * tau_val + noise(rng);
        s_val = std::max(0.0, s_val);

        std::normal_distribution<double> noise2(0.0, 0.02);
        double sigma_val = 0.05 * d_val + 0.1 * v_val + 0.03 * tau_val + noise2(rng);
        sigma_val = std::clamp(sigma_val, 0.0, 1.0);

        State result;
        result["s"] = s_val;
        result["sigma"] = sigma_val;
        return result;
    };

    Hyperedge H1("H1_hydrodynamic_loading", {"d", "v", "tau"}, {"s", "sigma"}, guard_H1, update_H1);
    model.add_hyperedge(H1);

    // H3: Substation failure
    GuardFunction guard_H3 = [](const State& state) {
        double s_val = std::get<double>(state.at("s"));
        double sigma_val = std::get<double>(state.at("sigma"));
        bool already_failed = std::get<bool>(state.at("P_fail"));
        return !already_failed && (s_val > 0.8 || sigma_val > 0.4);
    };

    UpdateFunction update_H3 = [](const State& state, std::mt19937& rng) {
        double s_val = std::get<double>(state.at("s"));
        double sigma_val = std::get<double>(state.at("sigma"));

        double logit = -3.0 + 1.4 * s_val + 3.0 * sigma_val;
        double p_fail = ExpressionEvaluator::sigmoid(logit);

        std::uniform_real_distribution<double> unif(0.0, 1.0);
        if (unif(rng) < p_fail) {
            State result;
            result["P_fail"] = true;
            return result;
        }
        return State{};  // Didn't fire
    };

    Hyperedge H3("H3_substation_failure", {"s", "sigma"}, {"P_fail"}, guard_H3, update_H3);
    model.add_hyperedge(H3);

    // H2: Systemic loss
    GuardFunction guard_H2 = [](const State& state) {
        bool P_fail = std::get<bool>(state.at("P_fail"));
        double s_val = std::get<double>(state.at("s"));
        double sigma_val = std::get<double>(state.at("sigma"));
        bool already_lost = std::get<bool>(state.at("Lambda"));
        return !already_lost && P_fail && (s_val > 1.0 || sigma_val > 0.5);
    };

    UpdateFunction update_H2 = [](const State& state, std::mt19937& rng) {
        double s_val = std::get<double>(state.at("s"));
        double sigma_val = std::get<double>(state.at("sigma"));

        double logit = -2.0 + 0.9 * s_val + 1.4 * sigma_val + 1.0;  // +1.0 for P_fail
        double p_loss = ExpressionEvaluator::sigmoid(logit);

        std::uniform_real_distribution<double> unif(0.0, 1.0);
        if (unif(rng) < p_loss) {
            State result;
            result["Lambda"] = true;
            return result;
        }
        return State{};
    };

    Hyperedge H2("H2_systemic_loss", {"s", "sigma", "P_fail"}, {"Lambda"}, guard_H2, update_H2);
    model.add_hyperedge(H2);

    return model;
}

// Simple exogenous driver (sinusoidal)
void update_exogenous(CausalHypergraph& model, int t) {
    const int period = 20;
    double phase = 2.0 * M_PI * t / period;

    double d = 0.5 + 2.2 * std::max(0.0, std::sin(phase));
    double v = 0.4 + 1.4 * std::max(0.0, std::sin(phase - 0.4));

    // Duration accumulates during flood
    double current_tau = std::get<double>(model.current_state().at("tau"));
    double tau = std::max(0.0, current_tau + (d > 2.0 ? 0.5 : -0.5));
    tau = std::min(8.0, tau);

    model.set_node_value("d", d);
    model.set_node_value("v", v);
    model.set_node_value("tau", tau);
}

int main() {
    std::cout << "Causal Hypergraph Simulator - Flood Cascade Example\n";
    std::cout << "====================================================\n\n";

    auto model = create_flood_model();

    const int num_steps = 15;
    for (int t = 0; t < num_steps; ++t) {
        update_exogenous(model, t);

        auto step_result = model.step();

        // Print state
        const auto& state = model.current_state();
        std::cout << "t=" << t << ": ";
        std::cout << "d=" << std::get<double>(state.at("d")) << " ";
        std::cout << "v=" << std::get<double>(state.at("v")) << " ";
        std::cout << "tau=" << std::get<double>(state.at("tau")) << " | ";
        std::cout << "s=" << std::get<double>(state.at("s")) << " ";
        std::cout << "sigma=" << std::get<double>(state.at("sigma")) << " | ";
        std::cout << "P_fail=" << std::get<bool>(state.at("P_fail")) << " ";
        std::cout << "Lambda=" << std::get<bool>(state.at("Lambda"));

        if (!step_result.fired_edges.empty()) {
            std::cout << " [FIRED: ";
            for (const auto& edge : step_result.fired_edges) {
                std::cout << edge << " ";
            }
            std::cout << "]";
        }
        std::cout << "\n";
    }

    std::cout << "\nEvent log: " << model.event_log().size() << " events\n";

    return 0;
}
