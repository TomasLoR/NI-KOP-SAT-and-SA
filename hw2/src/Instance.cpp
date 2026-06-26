#include "Instance.h"

Instance::Instance(const std::string& filepath) {
    parseFile(filepath);
}

void Instance::parseFile(const std::string& filepath) {
    std::ifstream infile(filepath);
    if (!infile.is_open()) {
        throw std::runtime_error("Couldnt open file " + filepath);
    }

    std::string line;
    std::string token;
    bool header_parsed = false;

    while (infile >> token) {
        if (token == "c") {
            // skip rest of line
            std::getline(infile, line);
        } else if (token == "p") {
            std::string type;
            infile >> type >> num_vars >> num_clauses;
            if (type != "mwcnf") {
                throw std::runtime_error("Invalid file format");
            }
            weights.reserve(num_vars);
            clauses.reserve(num_clauses);
            header_parsed = true;
        } else if (token == "w") {
            if (!header_parsed) throw std::runtime_error("Weights before header");
            parseWeights(infile);
        } else {
            if (!header_parsed) throw std::runtime_error("Clause before header");
            parseClause(token, infile);
        }
    }
}

void Instance::parseWeights(std::ifstream& infile) {
    int w;
    while (infile >> w && w != 0) {
        weights.push_back(w);
    }
    if (weights.size() != (size_t)num_vars) {
        if (weights.size() < (size_t)num_vars) {
            throw std::runtime_error("Not enough weights");
        }
    }
}

void Instance::parseClause(const std::string& token, std::ifstream& infile) {
    std::vector<int> current_clause;
    try {
        int lit = std::stoi(token);
        if (lit != 0) current_clause.push_back(lit);
        
        // reading rest of clause
        int l;
        while (infile >> l && l != 0) {
            current_clause.push_back(l);
        }
        clauses.push_back(current_clause);
    } catch (...) {
        // token wasnt a number
    }
}
