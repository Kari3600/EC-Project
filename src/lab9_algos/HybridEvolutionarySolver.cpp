#include "HybridEvolutionarySolver.h"

#include "../lab2_algos/GreedyCycle_2regret.h"

#include <algorithm>
#include <chrono>
#include <numeric>
#include <stdexcept>
#include <utility>

bool HybridEvolutionarySolver::containsSolution(const std::vector<int>& solution) const {
    return std::find(population.begin(), population.end(), solution) != population.end();
}

void HybridEvolutionarySolver::solve(const Problem& problem,
                                     std::vector<int>& solution,
                                     std::mt19937& rng) {
    using Clock = std::chrono::steady_clock;
    const auto startTime = Clock::now();

    if (timeMs < 0) throw std::invalid_argument("HEA timeMs cannot be negative");

    population.clear();
    trace.clear();
    iterations = 0;

    auto addInitial = [&](std::vector<int> candidate) {
        if (candidate.empty()) {
            candidate.resize(problem.getSize());
            std::iota(candidate.begin(), candidate.end(), 0);
            std::shuffle(candidate.begin(), candidate.end(), rng);
            candidate.resize(problem.minLength());
        } else if (static_cast<int>(candidate.size()) < problem.minLength()) {
            std::vector<bool> used(problem.getSize(), false);
            for (int node : candidate) used[node] = true;
            std::vector<int> freeNodes;
            for (int node = 0; node < problem.getSize(); ++node) {
                if (!used[node]) freeNodes.push_back(node);
            }
            std::shuffle(freeNodes.begin(), freeNodes.end(), rng);
            while (static_cast<int>(candidate.size()) < problem.minLength()) {
                candidate.push_back(freeNodes.back());
                freeNodes.pop_back();
            }
        }

        if (localSearch) localSearch->solve(problem, candidate, rng);
        if (!containsSolution(candidate)) population.push_back(std::move(candidate));
    };

    addInitial(solution);
    while (static_cast<int>(population.size()) < populationSize) {
        std::vector<int> candidate;
        addInitial(candidate);
    }

    for (const auto& member : population) trace.push_back(problem.evaluate(member));

    while (std::chrono::duration<double, std::milli>(Clock::now() - startTime).count() < timeMs) {
        std::uniform_int_distribution<int> parentDist(0, static_cast<int>(population.size()) - 1);
        const std::vector<int>& parentA = population[parentDist(rng)];
        const std::vector<int>& parentB = population[parentDist(rng)];

        std::vector<int> offspring;
        recombinator->recombine(problem, parentA, parentB, offspring, rng);
        if (localSearchAfter && localSearch) localSearch->solve(problem, offspring, rng);

        int offspringScore = problem.evaluate(offspring);
        bool duplicate = false;
        for (const auto& member : population) {
            if (problem.evaluate(member) == offspringScore) duplicate = true;
        }

        if (!duplicate) {
            int worst = 0;
            int worstScore = problem.evaluate(population[0]);
            for (int i = 1; i < static_cast<int>(population.size()); ++i) {
                int score = problem.evaluate(population[i]);
                if (score > worstScore) {
                    worstScore = score;
                    worst = i;
                }
            }
            if (offspringScore < worstScore) {
                population[worst] = std::move(offspring);
            }
            trace.push_back(offspringScore);
        }
        ++iterations;
    }

    int best = 0;
    for (int i = 1; i < static_cast<int>(population.size()); ++i) {
        if (problem.evaluate(population[i]) < problem.evaluate(population[best])) best = i;
    }
    solution = population[best];
}
