#ifndef RECOMBINATOR_H
#define RECOMBINATOR_H

#include "../Problem.h"

#include <random>
#include <vector>

class Recombinator {
    public:
        virtual void recombine(const Problem& problem,
                               const std::vector<int>& parentA,
                               const std::vector<int>& parentB,
                               std::vector<int>& offspring,
                               std::mt19937& rng) const = 0;
        virtual ~Recombinator() = default;
};

#endif