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
    /**
     * @brief The GSAT algorithm is a randomised SAT algorithm which attempts to flip variables in an interpretation to solve the problem
     * @brief https://en.wikipedia.org/wiki/WalkSAT
     * 
     * The GSAT algorithm has the following steps:
     * 1. Generate a random interpretation: If it satisfies the clause set, return it
     * 2. Flip a variable in the interpretation such that the maximal number of clauses in the set are satisfied
     * 3. Repeat step 2 some number of times and go to step 1 if the problem still hasn't been satisfied
     * The procedure is repeated until an interpretation is found or a limit is exceeded.
     * 
     * A further optimisation to avoid "plateaus" is walking, where based on a random probability the solver instead flips a random variable from a random unsatisfied clause
     * 
     */
    class GSAT : public Solver
    {
    public:
        /**
         * @brief Construct a new GSAT object
         * 
         * @param maxTries Maximum number of times to attempt to generate random interpretations and start flipping
         * @param maxFlips Maximum number of tries to attempt to flip a variable in the interpretation
         * @param walkingProbability Probability (0-1) to flip a variable from a random unsatisfied clause instead of the maximally satisfying variable
         * @param seed Random seed for generator
         */
        GSAT(unsigned int maxTries, unsigned int maxFlips, float walkingProbability, long long int seed);

        /**
         * @brief Attempts to solve the problem set using the WalkSAT algorithm
         * 
         * @return Solution: SATISFIABLE if a model is found within the limits, UNKNOWN otherwise
         */
        Solution solve() override;
    private:
        /**
         * @brief Maximum number of tries for generating random interpretations
         * 
         */
        unsigned int maxTries;

        /**
         * @brief Maximum number of flips in the inner loop after generating a random interpretation
         * 
         */
        unsigned int maxFlips;

        /**
         * @brief Probability (0-1) to flip a variable from a random unsatisfied clause instead of the maximally satisfying variable
         * 
         */
        float walkingProbability;

        /**
         * @brief Random seed for generator
         * 
         */
        long long int seed;
    };
}

#endif