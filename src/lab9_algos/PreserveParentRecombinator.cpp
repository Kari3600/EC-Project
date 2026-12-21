#include "PreserveParentRecombinator.h"

void PreserveParentRecombinator::recombine(const Problem& problem, const std::vector<int>& parentA, const std::vector<int>& parentB, std::vector<int>& offspring, std::mt19937& rng) const {
    std::vector<bool> inOther(problem.getSize(), false);
    for (int node : parentB) inOther[node] = true;

    offspring.clear();
    for (int node : parentA) {
        if (inOther[node]) offspring.push_back(node);
    }

    repairer->solve(problem, offspring, rng);
}