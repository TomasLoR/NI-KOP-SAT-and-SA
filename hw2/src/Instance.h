#ifndef INSTANCE_H
#define INSTANCE_H

#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>

class Instance {
public:
    int num_vars;
    int num_clauses;
    std::vector<int> weights; // 0-indexed, weights[i] is weight for variable i+1
    std::vector<std::vector<int>> clauses; // each clause is a vector of literals

    Instance(const std::string& filepath);

private:
    void parseFile(const std::string& filepath);
    void parseWeights(std::ifstream& infile);
    void parseClause(const std::string& token, std::ifstream& infile);
};

#endif
