#ifndef OWN_SOLVER_H
#define OWN_SOLVER_H

#include "../../Solver.h"
#include "../../Problem.h"

#include <string>
#include <vector>

struct OwnParams {
    double timeMs = 2500;
    int populationSize = 20;
    int candidates = 10;
    double destroyMin = 0.2;
    double destroyMax = 0.35;
    double recombProb = 0.5;
    double alpha = 0.5;      // regret weight in repair
    int maxSegment = 3;      // or-opt segment length
    double pertProb = 0.0;   // among non-recombination iterations: random moves instead of destroy-repair
    int strength = 10;
    int localPert = 0;
};

class OwnSolver : public Solver {
public:
    explicit OwnSolver(OwnParams params) : p(params) {}
    const char* getName() const override { return "Own"; }
    void solve(const Problem& problem, std::vector<int>& solution, std::mt19937& rng) override;
    std::map<std::string, std::any> getLastRunStatistics() const override {
        return {{"iterations", iterations}, {"accepted", accepted}, {"initialBest", initialBest}};
    }

private:
    void localSearch(std::vector<int>& tour, std::mt19937& rng, const std::vector<int>& active = {});
    void repair(std::vector<int>& tour, std::mt19937& rng);
    int eval(const std::vector<int>& tour) const;

    OwnParams p;
    int n = 0, K = 0;
    std::vector<int> D, C;
    std::vector<std::vector<int>> cand;
    std::vector<int> pos, queue;
    std::vector<char> inQ;
    int iterations = 0, accepted = 0, initialBest = 0;
};

#endif
