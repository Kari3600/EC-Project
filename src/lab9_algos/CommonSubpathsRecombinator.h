#ifndef COMMON_SUBPATHS_RECOMBINATOR_H
#define COMMON_SUBPATHS_RECOMBINATOR_H

#include "Recombinator.h"

class CommonSubpathsRecombinator : public Recombinator {
    public:
        void recombine(const Problem& problem,
                       const std::vector<int>& parentA,
                       const std::vector<int>& parentB,
                       std::vector<int>& offspring,
                       std::mt19937& rng) const override;
};

#endif