#include "Solver.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <numeric>

Solver::Solver(const Instance& inst, double c, int n)
    : instance(inst), cooling_coeff(c), inner_loop_iters(n) {
    
    std::random_device rd;
    rng.seed(rd());

    min_T = calculateMinT();
    T_init = calculateInitT(min_T);
}

void Solver::evaluate(Solution& sol) const {
    sol.weight = 0;
    sol.unsat_clauses = 0;
    sol.unsat_indices.clear();

    // calculating weight
    for (int i = 0; i < instance.num_vars; i++) {
        if (sol.assignment[i]) {
            sol.weight += instance.weights[i];
        }
    }

    // checking clauses
    for (size_t i = 0; i < instance.clauses.size(); ++i) {
        const auto& clause = instance.clauses[i];
        bool satisfied = false;
        for (int lit : clause) {
            int var_idx = std::abs(lit) - 1;
            bool val = sol.assignment[var_idx];
            if (lit < 0) val = !val;

            if (val) {
                satisfied = true;
                break;
            }
        }
        if (!satisfied) {
            sol.unsat_clauses++;
            sol.unsat_indices.push_back(i);
        }
    }
}

double Solver::calculateCost(const Solution& sol) const {
    double total_possible_weight = 0;
    for (int w : instance.weights) total_possible_weight += w;

    if (total_possible_weight == 0) return sol.unsat_clauses;

    // Normalized cost
    // 1.0 for each unsat clause
    // + fraction of weight NOT used (0..1)
    // so if unsat > 0, cost >= 1.0
    // if unsat == 0, cost < 1.0
    return (double)sol.unsat_clauses + (1.0 - (double)sol.weight / total_possible_weight);
}

Solution Solver::getNeighbor(const Solution& current) {
    Solution neighbor = current;
    int flip_idx = -1;

    // WalkSAT-like move or random move
    if (current.unsat_clauses > 0) {        
        if (!current.unsat_indices.empty()) {
            // pick random unsat clause
            std::uniform_int_distribution<> clause_dist(0, current.unsat_indices.size() - 1);
            int clause_idx = current.unsat_indices[clause_dist(rng)];
            
            // pick random variable from that clause
            const auto& clause = instance.clauses[clause_idx];
            std::uniform_int_distribution<> lit_dist(0, clause.size() - 1);
            int lit = clause[lit_dist(rng)];
            flip_idx = std::abs(lit) - 1;
        }
    }

    if (flip_idx == -1) {
        std::uniform_int_distribution<> dist(0, instance.num_vars - 1);
        flip_idx = dist(rng);
    }

    neighbor.assignment[flip_idx] = !neighbor.assignment[flip_idx];

    evaluate(neighbor);
    return neighbor;
}

Solution Solver::solve() {
    // initial random solution
    Solution current;
    current.assignment.resize(instance.num_vars);
    std::uniform_int_distribution<> dist(0, 1);
    for (int i = 0; i < instance.num_vars; ++i) {
        current.assignment[i] = dist(rng);
    }
    evaluate(current);

    int current_iteration = 0;
    Solution best = current;
    double current_cost = calculateCost(current);
    double best_cost = current_cost;

    double T = T_init;

    // outer loop (temp)
    while (T > min_T) {
        // inner loop (equilibrium length)
        for (int i = 0; i < inner_loop_iters; ++i) {
            current_iteration++;
            Solution neighbor = getNeighbor(current);
            double neighbor_cost = calculateCost(neighbor);

            double delta = neighbor_cost - current_cost;

            if (delta < 0) {
                // improvement
                current = neighbor;
                current_cost = neighbor_cost;
                if (current_cost < best_cost) {
                    best = current;
                    best_cost = current_cost;
                }
            } else {
                // worsening, accepting with probability
                double p = std::exp(-delta / T);
                std::uniform_real_distribution<> real_dist(0.0, 1.0);
                if (real_dist(rng) < p) {
                    current = neighbor;
                    current_cost = neighbor_cost;
                }
            }
        }
        T *= cooling_coeff;
    }

    iterations_to_best = current_iteration;

    return best;
}

double Solver::calculateMinT() const {
    double total_weight = 0;
    for (int w : instance.weights) {
        total_weight += w;
    }

    // smallest possible non zero change in cost (delta E)
    // happens when weight changes by 1 unit and unsat clauses remain same.
    double min_delta_cost = 1.0 / total_weight;

    // calculating min_T such that the probability of accepting the smallest 
    // worsening move is exactly target_prob
    double target_prob = 0.001; 
    return -min_delta_cost / std::log(target_prob);
}

double Solver::calculateInitT(double min_T) {
    // sample random moves to estimate average worsening delta
    std::vector<double> worsening_deltas;
    Solution current;
    current.assignment.resize(instance.num_vars);
    std::uniform_int_distribution<> dist(0, 1);
    for (int i = 0; i < instance.num_vars; ++i) current.assignment[i] = dist(rng);
    evaluate(current);
    double current_cost = calculateCost(current);

    int samples = 1000;
    for(int i = 0; i < samples; ++i) {
        Solution neighbor = getNeighbor(current);
        double neighbor_cost = calculateCost(neighbor);
        double delta = neighbor_cost - current_cost;
        if (delta > 0) {
            worsening_deltas.push_back(delta);
        }
        current = neighbor;
        current_cost = neighbor_cost;
    }

    double avg_delta = 0;
    if (!worsening_deltas.empty()) {
        double sum = 0;
        for(double d : worsening_deltas) sum += d;
        avg_delta = sum / worsening_deltas.size();
    } else {
        avg_delta = 1.0; // fallback
    }

    // acceptance probability for average worsening move
    double p_start = 0.8;
    double calculated_T = -avg_delta / std::log(p_start);
    
    return calculated_T;
}

int Solver::getIterationsToBest() const {
    return iterations_to_best;
}

std::string Solution::toString() const {
    std::string s;
    for (size_t i = 0; i < assignment.size(); ++i) {
        if (assignment[i]) s += std::to_string(i + 1) + " ";
        else s += std::to_string(-(int)(i + 1)) + " ";
    }
    s += "0";
    return s;
}