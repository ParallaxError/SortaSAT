//------------------------------
//- chaos.cpp
//------------------------------

#include "chaos.h"
#include <iostream>
#include <cstdint>

namespace sat_solver
{
    Chaos::Chaos(unsigned int maxTries, long long int seed)
    {
        this->maxTries = maxTries;
        this->seed = seed;
        constructClauseSet();
    }

    Solution Chaos::solve()
    {
        // Create seed generator
        std::mt19937_64 seedGen(seed);

        for (unsigned int i = 0; i < maxTries; i++)
        {
            DynamicBitset interpretation = DynamicBitset(numVariables, seedGen());
            // Check if it works!
            bool satisfies = true;
            for (Clause* clause : clauseSet) 
            {
                if (!clause->satisfiedBy(interpretation)) satisfies = false;
            }

            if (!satisfies) continue;

            // WOW, really?
#ifdef SHOW_MODEL
            std::cout << "Model found in " << i << " tries! ";
            printInterpretation(interpretation);
            std::cout << std::endl;
#endif
            return SATISFIABLE;
        }
        return UNKNOWN;
    }
}