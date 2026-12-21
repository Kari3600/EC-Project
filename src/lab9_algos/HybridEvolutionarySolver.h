#ifndef HYBRID_EVOLUTIONARY_SOLVER_H
#define HYBRID_EVOLUTIONARY_SOLVER_H

#include "../Solver.h"
#include "../Problem.h"
#include "Recombinator.h"

#include <string>
#include <vector>

class HybridEvolutionarySolver : public Solver {
public:
    HybridEvolutionarySolver(int populationSize, double timeMs, Solver* localSearch,
                             bool localSearchAfter,
                             Recombinator* recombinator) : populationSize(populationSize), timeMs(timeMs), localSearch(localSearch), localSearchAfter(localSearchAfter), recombinator(recombinator) {
        name = "HEA"; // + recombinator->name;
    }

    const char* getName() const override {
        return name.c_str();
    }
    void solve(const Problem& problem, std::vector<int>& solution, std::mt19937& rng) override;
    std::map<std::string, std::any> getLastRunStatistics() const override {
        return {
            {"iterations", iterations},
            {"populationSize", static_cast<int>(population.size())},
            {"trace", trace}
        };
    }

private:
    bool containsSolution(const std::vector<int>& solution) const;

    int populationSize;
    double timeMs;
    Solver* localSearch;
    bool localSearchAfter;
    Recombinator* recombinator;
    std::string name;

    std::vector<std::vector<int>> population;
    std::vector<int> trace;
    int iterations = 0;
};

#endif
