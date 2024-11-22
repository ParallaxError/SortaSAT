//------------------------------
//- classical_dpll.cpp
//------------------------------

#include "classical_dpll.h"

#ifdef DEBUG
#include <iostream>
#endif

namespace sat_solver
{
    ClassicalDPLL::ClassicalDPLL(long long int seed) :
        gen(seed), dis(0.0, 1.0)
    {
        constructClauseSet();
        p_assignment = new Assignment(numVariables);
    }

    bool ClassicalDPLL::unitPropagate(Clause& clause)
    {
        if (clause.satisfiedBy(p_assignment->assignments, p_assignment->definedInAssignment)) return false;

        // Exactly one literal must be undefined
        unsigned int literalIndex;
        unsigned int literalCount = 0;
        for (unsigned int i = 0; i < numVariables; i++)
        {
            if (clause.variableInClause(i) && !p_assignment->definedInAssignment.test(i))
            {
                literalIndex = i;
                literalCount++;
            }
            if (literalCount > 1) return false;
        }
        if (literalCount == 0) return false;

        // Propagate literal with polarity
#ifdef DEBUG
        std::cout << "Applying rule unit propagation to clause ";
        std::cout << clause;
        std::cout << " for variable ";
        if (!clause.polarityOf(literalIndex)) std::cout << "~";
        std::cout << literalIndex + 1 << std::endl;
#endif

        // Propagate last literal
        p_assignment->definedInAssignment.set(literalIndex);
        p_assignment->annotations.reset(literalIndex);
        p_assignment->assignmentOrder.push(literalIndex);
        if (clause.polarityOf(literalIndex)) p_assignment->assignments.set(literalIndex);
        else p_assignment->assignments.reset(literalIndex);

        return true;
    }

    bool ClassicalDPLL::pureLiteral()
    {
        for (unsigned int variableIndex = 0; variableIndex < numVariables; variableIndex++)
        {
            // If defined in M don't care
            if (p_assignment->definedInAssignment.test(variableIndex)) continue;

            bool foundInstance = false; // Used to check if variable just doesn't exist in clause set
            bool polarity = false;
            bool pure = true;

            for (Clause* clause : clauseSet)
            {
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
#ifdef DEBUG
            std::cout << "Applying rule pure literal to variable " << variableIndex + 1 << std::endl;
#endif

            p_assignment->definedInAssignment.set(variableIndex);
            p_assignment->annotations.reset(variableIndex);
            p_assignment->assignmentOrder.push(variableIndex);
            if (polarity) p_assignment->assignments.set(variableIndex);
            else p_assignment->assignments.reset(variableIndex);
            return true;
        }

        return false;
    }

    bool ClassicalDPLL::decide()
    {
        // If all literals are defined then return false
        if (p_assignment->definedInAssignment.all()) return false;

        std::vector<unsigned int> undefinedLiterals;
        for (unsigned int i = 0; i < numVariables; i++)
        {
            if (p_assignment->definedInAssignment.test(i)) continue;
            undefinedLiterals.push_back(i);
        }

        // Choose a random literal
        std::uniform_int_distribution<> decisionDistribution(0, undefinedLiterals.size() - 1);
        unsigned int decision = undefinedLiterals.at(decisionDistribution(gen));

        // Add to assignment with decision annotation
        p_assignment->definedInAssignment.set(decision);
        p_assignment->annotations.set(decision);
        p_assignment->assignmentOrder.push(decision);
        if (dis(gen) > 0.5) p_assignment->assignments.set(decision);
        else p_assignment->assignments.reset(decision);

#ifdef DEBUG
        std::cout << "Applying rule decision to variable ";
        if (!p_assignment->assignments.test(decision)) std::cout << "~";
        std::cout << decision + 1 << std::endl;
#endif

        return true;
    }

    bool ClassicalDPLL::fail(Clause& clause)
    {
        if (clause.satisfiedBy(p_assignment->assignments, p_assignment->definedInAssignment)) return false;
        if (!p_assignment->definedInAssignment.all()) return false;
        if (p_assignment->annotations.any()) return false;

#ifdef DEBUG
        std::cout << "Applying rule FailState" << std::endl;
#endif

        return true;
    }

    bool ClassicalDPLL::backtrack(Clause& clause)
    {
        if (clause.satisfiedBy(p_assignment->assignments, p_assignment->definedInAssignment)) return false;
        // Must have a decision literal
        if (!p_assignment->annotations.any()) return false;
        // Everything defined in clause must be defined in assignment
        for (unsigned int i = 0; i < numVariables; i++)
        {
            if (clause.variableInClause(i) && !p_assignment->definedInAssignment.test(i)) return false;
        }

        // Start popping until we obtain a decision literal
        unsigned int numAssignments = p_assignment->assignmentOrder.size();
        for (unsigned int i = 0; i < numAssignments; i++)
        {
            unsigned int index = p_assignment->assignmentOrder.top();
            p_assignment->assignmentOrder.pop();

            // Check if annotated literal, if so flip and return
            if (p_assignment->annotations.test(index))
            {
                p_assignment->annotations.reset(index);
                p_assignment->assignments.flip(index);
                p_assignment->assignmentOrder.push(index);
                
#ifdef DEBUG
                std::cout << "Applying rule backtrack to clause ";
                std::cout << clause;
                std::cout << " for variable ";
                if (!p_assignment->assignments.test(index)) std::cout << "~";
                std::cout << index + 1 << std::endl;
#endif

                return true;
            }

            p_assignment->annotations.reset(index);
            p_assignment->definedInAssignment.reset(index);
            p_assignment->assignments.reset(index);
        }

        return false;
    }

    Solution ClassicalDPLL::solve()
    {
        // Attempt pure literal elimination, keep applying rule until no changes
        while (pureLiteral());

        // Keep applying rules until we apply all without any changes, equivalent to non being applicable
        do
        {
            // Apply unit propagation, backtrack and fail on the clause set until none are applicable
            bool clauseSetNoChanges = true;
            do
            {
                clauseSetNoChanges = true;

                for (Clause* p_clause : clauseSet)
                {
                    Clause& clause = *p_clause;
                    if (unitPropagate(clause)) { clauseSetNoChanges = false; break; }
                    if (backtrack(clause)) { clauseSetNoChanges = false; break; }
                    if (fail(clause)) return UNSATISFIABLE; // Clause set is guaranteed unsatisfiable if this is true
                }
            } while (!clauseSetNoChanges);

        } while (decide()); // Attempt to add a new decision literal. If this returns false, we have a complete assignment

#ifdef SHOW_MODEL
        std::cout << "Model found! ";
        printInterpretation(p_assignment->assignments);
        std::cout << std::endl;
#endif

        return SATISFIABLE; 
    }
}