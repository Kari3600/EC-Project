#ifndef TEST_ALGO_H
#define TEST_ALGO_H

#include "ProgramArgs.h"
#include "Solver.h"
#include "lab7_algos/Destroyer.h"
#include "lab9_algos/Recombinator.h"

Destroyer* createDestroyer(ProgramArgs& args);
Recombinator* createRecombinator(ProgramArgs& args);
Solver* createSolver(ProgramArgs& args);

#endif