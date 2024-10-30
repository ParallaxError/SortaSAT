#ifndef SAT_SOLVER_GSAT_H_
#define SAT_SOLVER_GSAT_H_

//------------------------------
//- gsat.h
//------------------------------

#include "../clause.h"
#include "solver.h"
#include <cstdlib>
#include <cmath>

namespace sat_solver
{
    // GSAT solver from week 5. Similar to chaos, but flips bits in the random interpretation to maximise satisfied clauses
    // Also has a chance to randomly "sideways move" based on a supplied probability "walkingProbability"
    class GSAT : public Solver
    {
    public:
        GSAT(unsigned int maxTries, unsigned int maxFlips, float walkingProbability, long long int seed);

        Solution solve() override;
    private:
        unsigned int maxTries;
        unsigned int maxFlips;
        float walkingProbability;
        long long int seed;
    };
}

#endif