#ifndef SOLVER_H
#define SOLVER_H

#include "Instance.h"
#include <vector>
#include <random>

struct Solution {
    std::vector<bool> assignment; // true/false for each variable
    long long weight = -1; // sum of weights of true variables
    int unsat_clauses = -1; // number of unsatisfied clauses
    std::vector<int> unsat_indices; // indices of unsatisfied clauses
    
    std::string toString() const;
};

class Solver {
private:
    const Instance& instance;
    double T_init;
    double cooling_coeff;
    int inner_loop_iters;
    double min_T;
    // pseudo rng
    std::mt19937 rng;

    // calculates cost for a given assignment
    // normalized Cost = unsat + (1 - CurrentWeight / TotalWeight)
    // goal is to minimize the cost
    double calculateCost(const Solution& sol) const;
    
    // full evaluation of a solution
    void evaluate(Solution& sol) const;

    // getting a neighbor (flip one bit)
    Solution getNeighbor(const Solution& current);
    
    // calculates minimum temperature threshold
    double calculateMinT() const;
    
    // calculates initial temperature
    double calculateInitT(double min_T);
    
    int iterations_to_best = 0;

public:
    Solver(const Instance& inst, double c, int n);
    
    Solution solve();
    int getIterationsToBest() const;
};

#endif
