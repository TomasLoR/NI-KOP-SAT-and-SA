#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include "Instance.h"
#include "Solver.h"

void printUsage(const char* progName) {
    std::cout << "Usage: " << progName << " -c <cooling> -n <iters> <input_file>" << std::endl;
}

int main(int argc, char* argv[]) {
    double c = -1.0;
    int n = -1;
    std::string inputFile;

    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-c") {
            if (i + 1 < argc) c = std::stod(argv[++i]);
        } else if (arg == "-n") {
            if (i + 1 < argc) n = std::stoi(argv[++i]);
        } else {
            inputFile = arg;
        }
    }

    if (c == -1.0 || n == -1) {
        std::cerr << "Error: Cooling coefficient and iterations must be specified." << std::endl;
        printUsage(argv[0]);
        return 1;
    }

    if (inputFile.empty()) {
        std::cerr << "Error: No input file specified." << std::endl;
        return 1;
    }

    try {
        Instance instance(inputFile);
        Solver solver(instance, c, n);
        Solution sol = solver.solve();

        // extracting filename for output
        std::filesystem::path p(inputFile);
        std::string filename = p.stem().string();
        
        // matching required output format (wuf20-01 -> uf20-01)
        if (!filename.empty() && filename[0] == 'w') {
            filename = filename.substr(1);
        }
        
        if (sol.unsat_clauses > 0) {
            std::cout << filename << " INVALID" << std::endl;
        } else {
            std::cout << filename << " " << sol.weight << " " << sol.toString() << " " << solver.getIterationsToBest() << std::endl;
        }

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
