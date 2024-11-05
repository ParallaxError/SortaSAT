//------------------------------
//- cdcl.cpp
//------------------------------

#define DEBUG
#include "cdcl.h"
#include <iostream>
#include <algorithm>
#include <set>

namespace sat_solver
{
    CDCL::CDCL(long long int seed) :
        gen(seed), dis(0.0, 1.0)
    {
        constructClauseSet();
        p_assignment = new Assignment(numVariables);
        p_reasons = new std::vector<Reason>(numVariables);
        decisionLevel = 0;
    }

    // Same as the ClassicalDPLL implementation but includes the reason in p_reaasons
    bool CDCL::unitPropagate(Clause& clause)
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

        // Add this clause to the reason of the given variable
        p_reasons->at(literalIndex).p_clause = &clause;
        p_reasons->at(literalIndex).decisionLevel = decisionLevel;

        return true;
    }

    bool CDCL::pureLiteral()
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
#ifdef DEBUG
            std::cout << "Applying rule pure literal to variable " << variableIndex + 1 << std::endl;
            p_assignment->definedInAssignment.set(variableIndex);
            p_assignment->annotations.reset(variableIndex);
            p_assignment->assignmentOrder.push(variableIndex);
            if (polarity) p_assignment->assignments.set(variableIndex);
            else p_assignment->assignments.reset(variableIndex);
#endif

            // Update reason to nullptr
            p_reasons->at(variableIndex).p_clause = nullptr;
            p_reasons->at(variableIndex).decisionLevel = decisionLevel;

            return true;
        }

        return false;
    }

    // Updates the decision level after choosing a variable
    bool CDCL::decide()
    {
        // If all literals are defined then return false
        if (p_assignment->definedInAssignment.all()) return false;

        std::vector<unsigned int> undefinedLiterals;
        std::cout << p_assignment->definedInAssignment << std::endl;
        for (unsigned int i = 0; i < numVariables; i++)
        {
            // std::cout << "i = " << i << ", test = " << p_assignment->definedInAssignment.test(i) << std::endl;
            if (p_assignment->definedInAssignment.test(i)) continue;
            undefinedLiterals.push_back(i);
        }

        // Choose a random literal
        std::uniform_int_distribution<> decisionDistribution(0, undefinedLiterals.size() - 1);
        std::cout << undefinedLiterals.size() << std::endl;
        unsigned int decision = undefinedLiterals.at(decisionDistribution(gen));

        // Add to assignment with decision annotation
        p_assignment->definedInAssignment.set(decision);
        p_assignment->annotations.set(decision);
        p_assignment->assignmentOrder.push(decision);
        p_assignment->assignments.reset(decision);

        decisionLevel++;
        p_reasons->at(decision).decisionLevel = decisionLevel;
        p_reasons->at(decision).p_clause = nullptr;

#ifdef DEBUG
        std::cout << "Applying rule decision to variable ";
        if (!p_assignment->assignments.test(decision)) std::cout << "~";
        std::cout << decision + 1;
        std::cout << ", level " << decisionLevel << std::endl;
#endif

        return true;
    }

    bool CDCL::fail(Clause& clause)
    {
        if (clause.satisfiedBy(p_assignment->assignments, p_assignment->definedInAssignment)) return false;

        for (unsigned int i = 0; i < numVariables; i++)
        {
            if (clause.variableInClause(i) && !p_assignment->definedInAssignment.test(i)) return false;
        }

        if (decisionLevel != 0) return false;
        std::cout << "Applying rule FailState" << std::endl;
        return true;
    }

    // Add a learnt clause to the clause set
    void CDCL::learn(Clause* clause)
    {
#ifdef DEBUG
        std::cout << "Learning " << clause << std::endl;
#endif
        clauseSet.push_back(clause);
        numClauses++;
    }

    // https://homepage.cs.uiowa.edu/~tinelli/papers/NieOT-JACM-06.pdf page 8-11 describes the conflict graph and finding the Unique Implication Point
    unsigned int CDCL::analyseConflict(Clause& conflictingClause, Clause** pp_outClause)
    {
        unsigned int counter = 0, level = 0, current;
        DynamicBitset seen(numVariables);
        Clause* reason = &conflictingClause;
        std::set<int> outClauseSet;

        // Copy assignments order
        std::stack<unsigned int> assignmentOrderCopy(p_assignment->assignmentOrder);

        do
        {
            for (unsigned int variable : reason->toVector())
            {
                if (!seen.test(variable))
                {
                    seen.set(variable);
                    if (p_reasons->at(variable).decisionLevel == decisionLevel)
                        counter++;
                    else if (p_reasons->at(variable).decisionLevel > 0)
                    {
                        if (p_assignment->assignments.test(variable)) outClauseSet.insert(-(variable + 1));
                        else outClauseSet.insert(variable + 1);

                        level = std::max(level, p_reasons->at(variable).decisionLevel);
                    }
                }
            }

            do
            {
                current = assignmentOrderCopy.top();
                reason = p_reasons->at(current).p_clause;

                // Equivalent to undoOne()
                assignmentOrderCopy.pop();
            } while (!seen.test(current));
            counter--;
        } while (counter > 0);

        if (p_assignment->assignments.test(current)) outClauseSet.insert(-(current + 1));
        else outClauseSet.insert(current + 1);

        *pp_outClause = new Clause(numVariables, outClauseSet);

        return level;
    }

    bool CDCL::backjump(Clause& clause)
    {
        if (clause.satisfiedBy(p_assignment->assignments, p_assignment->definedInAssignment)) return false;
        // Must have a decision literal
        if (!p_assignment->annotations.any()) return false;
        // Everything defined in clause must be defined in assignment
        for (unsigned int i = 0; i < numVariables; i++)
        {
            if (clause.variableInClause(i) && !p_assignment->definedInAssignment.test(i)) return false;
        }

        // Find the reason for the the conflict and find how far back to backjump
        Clause* backjumpClause;
        unsigned int newDecisionLevel = analyseConflict(clause, &backjumpClause);
        
        // Undo assignments until we reach the new decisionLevel
        while ((decisionLevel > newDecisionLevel) && (p_assignment->assignmentOrder.size() > 0))
        {
            unsigned int index = p_assignment->assignmentOrder.top();

            if (p_assignment->annotations.test(index)) decisionLevel = p_reasons->at(index).decisionLevel - 1;
            
            p_assignment->assignmentOrder.pop();
            p_assignment->annotations.reset(index);
            p_assignment->definedInAssignment.reset(index);
            p_assignment->assignments.reset(index);

            p_reasons->at(index).decisionLevel = 0;
            p_reasons->at(index).p_clause = nullptr;
        }

#ifdef DEBUG
        if (p_assignment->assignmentOrder.size())
        {
            std::cout << "Applying rule backjump to clause ";
            std::cout << clause;
            std::cout << " for variable ";
            if (!p_assignment->assignments.test(p_assignment->assignmentOrder.top())) std::cout << "~";
            std::cout << p_assignment->assignmentOrder.top() + 1;
            std::cout << ", backjump clause " << *backjumpClause << std::endl;
        }
        else
        {
            std::cout << "Applying rule backjump to clause ";
            std::cout << clause;
            std::cout << " back to decision level 0";
            std::cout << ", backjump clause " << *backjumpClause << std::endl;

        }
#endif

        // Learn clause
        learn(backjumpClause);

        return true;
    }

    Solution CDCL::solve()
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

                for (unsigned int clauseIndex = 0; clauseIndex < numClauses; clauseIndex++)
                {
                    Clause& clause = *(clauseSet.at(clauseIndex));
                    if (unitPropagate(clause)) { clauseSetNoChanges = false; break; }
                    if (fail(clause)) return UNSATISFIABLE; // Clause set is guaranteed unsatisfiable if this is true
                    if (backjump(clause)) { clauseSetNoChanges = false; break; }
                }
            } while (!clauseSetNoChanges);

        } while (decide()); // Attempt to add a new decision literal. If this returns false, we have a complete assignment

        std::cout << "Model found! ";
        printInterpretation(p_assignment->assignments);
        std::cout << std::endl;
        return SATISFIABLE; 
    }
}