#ifndef PRESERVE_PARENT_RECOMBINATOR
#define PRESERVE_PARENT_RECOMBINATOR

#include "Recombinator.h"
#include "../Solver.h"

class PreserveParentRecombinator : public Recombinator {
    public:
        PreserveParentRecombinator(Solver* repairer) : repairer(repairer) {};
        void recombine(const Problem& problem,
                       const std::vector<int>& parentA,
                       const std::vector<int>& parentB,
                       std::vector<int>& offspring,
                       std::mt19937& rng) const override;
    private:
        Solver* repairer;
};

#endif