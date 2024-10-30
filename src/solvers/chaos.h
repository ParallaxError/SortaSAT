#ifndef SAT_SOLVER_CHAOS_H_
#define SAT_SOLVER_CHAOS_H_

//------------------------------
//- chaos.h
//------------------------------

#include "../clause.h"
#include "solver.h"
#include <cstdlib>
#include <cmath>

namespace sat_solver
{
    // Chaos solver from week 5: Just keep generating random interpretations and hope that one works!!!
    class Chaos : public Solver
    {
    public:
        Chaos(unsigned int maxTries, long long int seed);

        Solution solve() override;
    private:
        unsigned int maxTries;
        long long int seed;
    };
}

#endif