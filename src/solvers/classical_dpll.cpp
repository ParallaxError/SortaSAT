//------------------------------
//- classical_dpll.cpp
//------------------------------

#include "classical_dpll.h"
#include <iostream>

namespace sat_solver
{
    ClassicalDPLL::ClassicalDPLL(long long int seed)
    {
        this->seed = seed;
        constructClauseSet();
        p_assignment = new Assignment(numVariables);
    }

    // If assignment doesn't model clause and there exists literal in clause but not assignment, add it
    bool ClassicalDPLL::unitPropagate(Clause& clause)
    {
        // TODO: Bitwise and necessary?
        DynamicBitset interpretation(p_assignment->assignments);
        interpretation &= p_assignment->definedInAssignment;

        // Check if satisfies, return false if so
        if (clause.satisfiedBy(interpretation)) return false;

        // Iterate through clauses and attempt to find one in clause but not in assignment
        for (unsigned int i = 0; i < numVariables; i++)
        {
            if (!clause.variableInClause(i)) continue;
            if (p_assignment->definedInAssignment.test(i)) continue;

            // Add to clause and return true
            p_assignment->definedInAssignment.set(i);
            p_assignment->annotations.reset(i);
            if (clause.polarityOf(i)) p_assignment->assignments.set(i);
            else p_assignment->assignments.reset(i);
        }

        return false;
    }

    // If a literal only occurs in one polarity in the clause set, we can just add it in that polarity to the assignment as confirmed
    bool ClassicalDPLL::pureLiteral()
    {
        for (unsigned int variableIndex = 0; variableIndex < numVariables; variableIndex++)
        {
            // If defined in M don't care
            if (p_assignment->definedInAssignment.test(variableIndex)) continue;

            bool foundInstance = false; // Used to check if variable just doesn't exist in clause set
            bool polarity = false;
            bool pure = true;

            for (unsigned int clauseIndex = 0; clauseIndex < numClauses; clauseIndex++)
            {
                Clause* clause = clauseSet[clauseIndex];
                if (!clause->variableInClause(variableIndex)) continue;

                if (!foundInstance)
                {
                    foundInstance = true;
                    polarity = clause->polarityOf(variableIndex);
                }
                else
                {
                    // Different polarity? Not pure, move on
                    if (polarity != clause->polarityOf(variableIndex))
                    {
                        pure = false;
                        break;
                    }
                }
            }

            if (!pure) continue;

            // Found our pure literal!
            // Add it to the assignment and return true
            p_assignment->definedInAssignment.set(variableIndex);
            p_assignment->annotations.reset(variableIndex);
            if (polarity) p_assignment->assignments.set(variableIndex);
            else p_assignment->assignments.reset(variableIndex);
            return true;
        }

        return false;
    }

    // TODO: Backtrack order matters bruh! Figure smth out
}