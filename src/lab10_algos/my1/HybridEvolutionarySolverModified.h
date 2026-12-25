#ifndef HYBRID_EVOLUTIONARY_SOLVER_H_MODIFIED
#define HYBRID_EVOLUTIONARY_SOLVER_H_MODIFIED

#include "../../Solver.h"
#include "../../Problem.h"
#include "../../lab9_algos/Recombinator.h"
#include "../../lab6_algos/ILS.h"


#include <string>
#include <vector>

class HybridEvolutionarySolverModified : public Solver {
public:
    HybridEvolutionarySolverModified(int populationSize, double timeMs, Solver* localSearch,
                             bool localSearchAfter,
                             Recombinator* recombinator) : populationSize(populationSize), timeMs(timeMs), localSearch(localSearch), localSearchAfter(localSearchAfter), recombinator(recombinator) {
        name = "HEA";
    }

    const char* getName() const override {
        return name.c_str();
    }
    void solve(const Problem& problem, std::vector<int>& solution, std::mt19937& rng) override;
    std::map<std::string, std::any> getLastRunStatistics() const override {
        return {
            {"iterations", iterations},                 // offspring constructed in the main loop
            {"accepted", accepted},                     // offspring that replaced the worst solution
            {"duplicates", duplicates},                 // offspring rejected as copies
            {"initialDuplicates", initialDuplicates},   // copies rejected in the initial population
            {"populationScores", scores},               // objectives of the final population
            {"avgCommonNodes", avgCommonNodes},         // final population: average common nodes of a pair
            {"avgCommonEdges", avgCommonEdges}          // final population: average common edges of a pair
        };
    }

private:
    bool containsScore(int score) const;

    ILS perturber{nullptr, Perturbation::RandomMoves, /*strength*/ 5, /*timeMs*/ 0};
    int populationSize;
    double timeMs;
    Solver* localSearch;
    bool localSearchAfter;
    Recombinator* recombinator;
    std::string name;

    std::vector<std::vector<int>> population;
    std::vector<int> scores;   // objective of every solution in the population
    int iterations = 0;
    int accepted = 0;
    int duplicates = 0;
    int initialDuplicates = 0;
    int avgCommonNodes = 0;
    int avgCommonEdges = 0;
};

#endif
