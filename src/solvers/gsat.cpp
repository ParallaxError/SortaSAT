//------------------------------
//- gsat.cpp
//------------------------------

#include "gsat.h"
#include <iostream>
#include <cstdint>

namespace sat_solver
{
    GSAT::GSAT(unsigned int maxTries, unsigned int maxFlips, float walkingProbability, long long int seed)
    {
        this->maxTries = maxTries;
        this->maxFlips = maxFlips;
        this->walkingProbability = walkingProbability;
        this->seed = seed;
        constructClauseSet();
    }

    // GSAT Algorithm: Start the same as chaos. Generate random interpretations and return them if they satisfy the clause set
    // If they don't satisfy, try to flip some variables. Either choose the variables that satisfy the most clauses when flipped or a random variable in an unsatisfied clause
    Solution GSAT::solve()
    {
        // Need to generate random uniform numbers in range 0 to 1 for walking
        // TODO: Can seed here. Infact, can ditch rd alltogether in this, chaos AND DynamicBitset
        std::mt19937 gen(seed);
        std::uniform_int_distribution<long long int> seedDis(0, INT_MAX);
        std::uniform_real_distribution<> dis(0.0, 1.0);

        for (unsigned int i = 0; i < maxTries; i++)
        {
            DynamicBitset interpretation = DynamicBitset(numVariables, seedDis(gen));
            for (unsigned int j = 0; j < maxFlips; j++)
            {
                // Check if it works!
                bool satisfies = true;
                for (unsigned int clauseIndex = 0; clauseIndex < numClauses; clauseIndex++) 
                {
                    if (!clauseSet[clauseIndex]->satisfiedBy(interpretation)) satisfies = false;
                }

                if (satisfies)
                {
                    std::cout << "Model found in " << i << " tries after " << j << " flips! ";
                    printInterpretation(interpretation);
                    std::cout << std::endl;
                    return SATISFIABLE; 
                }

                // Try flipping a variable in the interpretation, and walk if needed
                if (dis(gen) > walkingProbability)
                {
                    // Pick randomly a flip that causes the maximal number of satisfied clauses
                    int maxSatisfiedCount = -1, maxSatisfiedIndex = 0;
                    // Used to decrease the probability of switching to another maximal clause
                    unsigned int maxDuplicatesCount = 1;
                    // Wow, thats a LOT of nested loops... Can't really think of a better way to do this. Modulisation seems unnecessary since this feature is GSAT specific
                    for (int k = 0; k < numVariables; k++)
                    {
                        // Count how many clauses are satisfied
                        interpretation.flip(k);
                        unsigned int count = 0;
                        for (int l = 0; l < numClauses; l++) if (clauseSet[l]->satisfiedBy(interpretation)) count++;

                        if (count > maxSatisfiedCount) 
                        {
                            maxSatisfiedCount = count;
                            maxSatisfiedIndex = k;
                            maxDuplicatesCount = 1;
                        }
                        else if (count == maxSatisfiedCount)
                        {
                            // Choose randomly whether to pick this equally good flip
                            // The chance of a given element being chosen should decrease so any maximal variable is equally likely
                            maxDuplicatesCount++;
                            if (dis(gen) < (1.0 / maxDuplicatesCount)) { maxSatisfiedIndex = k; }
                        }                        

                        // Flip back
                        interpretation.flip(k);
                    }

                    // Flip the maximally satisfying variable and continue
                    interpretation.flip(maxSatisfiedIndex);
                }
                else
                {
                    // Randomly select a clause which is false in our set with this interpretation
                    // Use the same decreasing probability as for the other case to ensure an even distribution
                    unsigned int unsatisfiedClausesCount = 0;
                    unsigned int index = 0;
                    Clause* unsatisfiedClause;

                    for (int k = 0; k < numClauses; k++)
                    {
                        if (!clauseSet[k]->satisfiedBy(interpretation))
                        {
                            unsatisfiedClausesCount++;
                            if (dis(gen) < (1.0 / unsatisfiedClausesCount)) unsatisfiedClause = clauseSet[k];
                        }
                    }

                    // Find a random clause that is satisfied in k
                    // TODO: Reminder to cull empty clauses. If one is present we should actually always mark false... but idk if empty clauses r possible
                    unsigned int variableToFlip = 0;
                    do
                    {
                        variableToFlip = numVariables * dis(gen);
                        if (variableToFlip == numVariables) variableToFlip = numVariables - 1;
                    } while (!unsatisfiedClause->variableInClause(variableToFlip));

                    interpretation.flip(variableToFlip);
                }
            }  
        }

        return UNKNOWN;
    }
}