#include "HybridEvolutionarySolverModified.h"

#include <algorithm>
#include <chrono>
#include <numeric>
#include <stdexcept>
#include <utility>

bool HybridEvolutionarySolverModified::containsScore(int score) const {
    return std::find(scores.begin(), scores.end(), score) != scores.end();
}

void HybridEvolutionarySolverModified::solve(const Problem& problem,
                                     std::vector<int>& solution,
                                     std::mt19937& rng) {
    using Clock = std::chrono::steady_clock;
    const auto startTime = Clock::now();

    if (timeMs < 0) throw std::invalid_argument("HEA timeMs cannot be negative");
    if (populationSize < 2) throw std::invalid_argument("HEA populationSize must be at least 2");

    population.clear();
    scores.clear();
    iterations = 0;
    accepted = 0;
    duplicates = 0;
    initialDuplicates = 0;

    // Initial population: random solutions improved by local search. Copies (solutions with
    // the same objective value) are not added, a new random solution is generated instead.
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
        int score = problem.evaluate(candidate);
        if (containsScore(score)) {
            ++initialDuplicates;
            return;
        }
        population.push_back(std::move(candidate));
        scores.push_back(score);
    };

    addInitial(solution);
    while (static_cast<int>(population.size()) < populationSize) {
        addInitial({});
    }

    const int size = static_cast<int>(population.size());
    std::uniform_int_distribution<int> parentDist(0, size - 1);
    std::uniform_int_distribution<int> otherDist(0, size - 2);

    // Steady state with elite selection: the offspring replaces the worst solution if it is
    // better than it and its objective differs from the objectives of all solutions.
    while (std::chrono::duration<double, std::milli>(Clock::now() - startTime).count() < timeMs) {
        // two different parents drawn with the uniform probability
        int a = parentDist(rng);
        int b = otherDist(rng);
        if (b >= a) ++b;

        std::vector<int> offspring;

        //std::uniform_int_distribution<int> method(0, 1);
        std::uniform_int_distribution<int> probablilty_methods(0, 9);
        
        if(probablilty_methods(rng) < 2){
            recombinator->recombine(problem, population[a], population[b], offspring, rng);
        }
        else{
            offspring = population[a];
            std::vector<bool> selected(problem.getSize(), false);
            for (int v : offspring) selected[v] = true;
            perturber.randomMoves(offspring, selected, rng);
        }

        if (localSearchAfter && localSearch) localSearch->solve(problem, offspring, rng);
        ++iterations;

        int offspringScore = problem.evaluate(offspring);
        if (containsScore(offspringScore)) {
            ++duplicates;
            continue;
        }


        int worst = static_cast<int>(std::max_element(scores.begin(), scores.end()) - scores.begin());

        if (offspringScore < scores[worst]) {
            population[worst] = std::move(offspring);
            scores[worst] = offspringScore;
            ++accepted;
        }
        // else if (probablilty_accept_worse(rng) == 0){
        //     int best = static_cast<int>(std::min_element(scores.begin(), scores.end()) - scores.begin());
        //     std::uniform_int_distribution<int> throw_out_random(0,  size - 1);
        //     int t = throw_out_random(rng);
        //     if(best == t){
        //         t = (t+1)%(size-1);
        //     }
        //     population[t] = std::move(offspring);
        //     scores[t] = offspringScore;
        // }
    }

    // diversity of the final population: average number of common nodes and common (undirected)
    // edges over all pairs of solutions
    long long commonNodesSum = 0, commonEdgesSum = 0, pairs = 0;
    for (int i = 0; i < size; ++i) {
        std::vector<bool> inI(problem.getSize(), false);
        std::vector<int> nextI(problem.getSize(), -1), prevI(problem.getSize(), -1);
        const auto& p = population[i];
        for (size_t k = 0; k < p.size(); ++k) {
            inI[p[k]] = true;
            nextI[p[k]] = p[(k + 1) % p.size()];
            prevI[p[k]] = p[(k + p.size() - 1) % p.size()];
        }
        for (int j = i + 1; j < size; ++j) {
            const auto& q = population[j];
            for (size_t k = 0; k < q.size(); ++k) {
                int u = q[k], v = q[(k + 1) % q.size()];
                if (inI[u]) ++commonNodesSum;
                if (inI[u] && (nextI[u] == v || prevI[u] == v)) ++commonEdgesSum;
            }
            ++pairs;
        }
    }
    avgCommonNodes = static_cast<int>((commonNodesSum + pairs / 2) / pairs);
    avgCommonEdges = static_cast<int>((commonEdgesSum + pairs / 2) / pairs);

    int best = static_cast<int>(std::min_element(scores.begin(), scores.end()) - scores.begin());
    solution = population[best];
}
