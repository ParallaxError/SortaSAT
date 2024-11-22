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
    /**
     * @brief Chaos solver from week 5: Just keep generating random interpretations until one satisfies or we run out of time
     * 
     */
    class Chaos : public Solver
    {
    public:
        /**
         * @brief Construct a new Chaos object
         * 
         * @param maxTries Maximum number of interpretations to generate and check satisfiability for
         * @param seed Random seed
         */
        Chaos(unsigned int maxTries, long long int seed);

        /**
         * @brief Simple algorithm: Repeat maxTries times, generate a random interpretation, return SATISFIABLE
         * 
         * @return Solution: SATISFIABLE if model found within maxTries, UNKNOWN otherwise
         */
        Solution solve() override;
    private:
        /**
         * @brief Maximum number of interpretations to generate and check satisfiability for
         * 
         */
        unsigned int maxTries;

        /**
         * @brief Random seed
         * 
         */
        long long int seed;
    };
}

#endif