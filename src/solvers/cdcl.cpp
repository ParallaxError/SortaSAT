//------------------------------
//- cdcl.cpp
//------------------------------

#include "cdcl.h"
#include <iostream>
#include <algorithm>
#include <iterator>
#include <set>
#define DEBUG

namespace sat_solver
{
    CDCL::CDCL(long long int seed) :
        gen(seed), dis(0.0, 1.0)
    {
        constructClauseSet();
        p_assignment = new Assignment(numVariables);
        p_reasons = new std::vector<Reason>(numVariables);
        p_propagationQueue = new std::queue<int>();
        p_positiveWatchList = new std::vector< std::set<Clause*> >(numVariables);
        p_negativeWatchList = new std::vector< std::set<Clause*> >(numVariables);
        decisionLevel = 0;
        failState = false;
    }

    // Sets a variable and adds it to the propagation queue for later
    // Return true if a conflict wasn't encountered, and false otherwise
    bool CDCL::setVariable(unsigned int index, bool polarity, bool decision, Clause* reason)
    {
        // If already defined in assigment, this assignment may be conflicting with the preexisting one. Return false if so
        if (p_assignment->definedInAssignment.test(index))
        {
            if (p_assignment->assignments.test(index) == polarity) return true;
            return false; // Conflicting assignment, handle this with CDCL and an attempted backjump
        }

        p_assignment->definedInAssignment.set(index);
        p_assignment->assignmentOrder.push(index);
        if (polarity) p_assignment->assignments.set(index);
        else p_assignment->assignments.reset(index);

        // Decisions have nullptr reason, increment decisionLevel
        if (decision)
        {
            decisionLevel++;
            p_assignment->annotations.set(index);
            p_reasons->at(index).p_clause = nullptr;
        }
        else
        {
            p_assignment->annotations.reset(index);
            p_reasons->at(index).p_clause = reason;
        }

        p_reasons->at(index).decisionLevel = decisionLevel;
        if (polarity) p_propagationQueue->push(index + 1);
        else p_propagationQueue->push(-(index + 1));

        return true;
    }

    // Return conflict clause if conflict occurs, nullptr otherwise
    Clause* CDCL::processPropagationQueue()
    {
        // Keep popping elements and processing them with unitPropagate until we encounter a conflict or reach the end
        while (p_propagationQueue->size())
        {
            int literal = p_propagationQueue->front();
            p_propagationQueue->pop();

            // Make a copy of the watchers set for this literal and iterate over it
            // TODO: Copy instead of move if segfault
            std::set<Clause*> copy = std::move((literal > 0) ? p_negativeWatchList->at(literal - 1) : p_positiveWatchList->at(-literal - 1));
            for (Clause* p_clause : copy)
            {
                // Attempt propagation: Report if we have a conflict
                unsigned int index = (literal > 0) ? literal - 1 : -literal - 1;
                if (!unitPropagate(*p_clause, index, literal > 0))
                {
                    // Conflict found: Empty the queue and return this as the conflict clause
                    p_propagationQueue->empty();
                    return p_clause;
                }
            }
        }

        return nullptr;
    }

    // Returns true if unit propagation occurs and false otherwise
    bool CDCL::unitPropagate(Clause& clause, unsigned int index, bool polarity)
    {
        // If the clause is already satisfied, no need to propagate any literal
        if (clause.satisfiedBy(p_assignment->assignments, p_assignment->definedInAssignment)) return true;

        // Attempt to replace the watched literal. TODO: Should store the other watched literal in memory
        bool otherWatchedLiteralFound = false; // To avoid checking if the iterated variable is watched twice, we store if we've already encountered it
        bool alternativeLiteralFound = false;
        unsigned int alternativeLiteralIndex;
        unsigned int otherWatchedLiteralIndex;
        for (unsigned int j = 0; j < numVariables; j++)
        {
            if (otherWatchedLiteralFound && alternativeLiteralFound) break;

            if (j == index) continue;
            if (clause.variableInClause(j) &&                                                                                      // Should be in this clause
                ((!p_assignment->definedInAssignment.test(j)) || (p_assignment->assignments.test(j) == clause.polarityOf(j))))     // Potential alternative is either undefined or true in the clause
            {
                // Found a literal to switch to, go on and switch
                if (otherWatchedLiteralFound)
                {
                    alternativeLiteralFound = true;
                    alternativeLiteralIndex = j;
                    break;
                }
                // Ensure this variable isn't the other watched variable
                // TODO: Can this be sacrificed for by saving the other watched variable in memory, also eliminates O(n) search in unitPropagate?
                std::set<Clause*>& otherVariableClauses = clause.polarityOf(j) ? p_positiveWatchList->at(j) : p_negativeWatchList->at(j);
                if (otherVariableClauses.find(&clause) != otherVariableClauses.end()) // Clause is in set, this is the other watched literal. Keep going
                {
                    otherWatchedLiteralFound = true;
                    otherWatchedLiteralIndex = j;
                }
                else
                {
                    // Found a literal to switch to, go on and switch
                    alternativeLiteralFound = true;
                    alternativeLiteralIndex = j;
                    continue;
                }
            }
        }

        // Don't unit propagate, we can switch the watched literal to this new one
        if (alternativeLiteralFound)
        {
            std::set<Clause*>& newWatchersList = clause.polarityOf(alternativeLiteralIndex) ? p_positiveWatchList->at(alternativeLiteralIndex) : p_negativeWatchList->at(alternativeLiteralIndex);
            newWatchersList.insert(&clause);

            // Remove this clause from the current literals watchers set
            std::set<Clause*>& watchersList = clause.polarityOf(index) ? p_negativeWatchList->at(index) : p_positiveWatchList->at(index);
            watchersList.erase(&clause);
            return true;
        }
        // Try and unit propagate with this clause, we either succesfully do it or encounter a conflict. If this returns false, we found a conflict
        else
        {
            #ifdef DEBUG
                std::cout << "Applying rule unit propagation to clause ";
                std::cout << clause;
                std::cout << " for variable ";
                if (!clause.polarityOf(otherWatchedLiteralIndex)) std::cout << "~";
                std::cout << otherWatchedLiteralIndex + 1 << std::endl;
            #endif

            return setVariable(otherWatchedLiteralIndex, clause.polarityOf(otherWatchedLiteralIndex), false, &clause);
        }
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
#endif
            setVariable(variableIndex, polarity, false, nullptr);
            

            return true;
        }

        return false;
    }

    // Updates the decision level after choosing a variable
    bool CDCL::decide()
    {
        // If all literals are defined, or an unresolvable conflict has occured then then return false
        if (p_assignment->definedInAssignment.all()) return false;

        std::vector<unsigned int> undefinedLiterals;
        for (unsigned int i = 0; i < numVariables; i++)
        {
            // std::cout << "i = " << i << ", test = " << p_assignment->definedInAssignment.test(i) << std::endl;
            if (p_assignment->definedInAssignment.test(i)) continue;
            undefinedLiterals.push_back(i);
        }

        // Choose a random literal
        std::uniform_int_distribution<> decisionDistribution(0, undefinedLiterals.size() - 1);
        unsigned int decision = undefinedLiterals.at(decisionDistribution(gen));

#ifdef DEBUG
        std::cout << "Applying rule decision to variable ";
        if (!p_assignment->assignments.test(decision)) std::cout << "~";
        std::cout << decision + 1;
        std::cout << ", level " << decisionLevel << std::endl;
#endif

        // Add to assignment with decision annotation
        setVariable(decision, false, true, nullptr);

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

        // Watch two literals in this new clause
        // TODO: Clean
        int count = 0;
        for (unsigned int variableIndex = 0; variableIndex < numVariables; variableIndex++)
        {
            if (clause->variableInClause(variableIndex))
            {
                count++;
            }
        }

        if (count < 2) return;
        count = 0;
        for (unsigned int variableIndex = 0; variableIndex < numVariables; variableIndex++)
        {
            if (clause->variableInClause(variableIndex))
            {
                std::set<Clause*>& watchedList = clause->polarityOf(variableIndex) ? p_positiveWatchList->at(variableIndex) : p_negativeWatchList->at(variableIndex);
                watchedList.insert(clause);
                if (count == 1) break;
                count++;
            }
        }
    }

    // https://homepage.cs.uiowa.edu/~tinelli/papers/NieOT-JACM-06.pdf page 8-11 describes the conflict graph and finding the Unique Implication Point
    unsigned int CDCL::analyseConflict(Clause& conflictingClause, Clause** pp_outClause, int* p_outNumVariables)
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
        *p_outNumVariables = outClauseSet.size();

        return level;
    }

    bool CDCL::backjump(Clause& clause)
    {
        // TODO: Can comment these preconditions, should be asserted by unitPropagate and setVariable (except annotation check)
        //if (clause.satisfiedBy(p_assignment->assignments, p_assignment->definedInAssignment)) return false;
        // Must have a decision literal
        if (decisionLevel == 0) return false;

        // Find the reason for the the conflict and find how far back to backjump
        Clause* backjumpClause;
        int clauseNumVariables;
        unsigned int newDecisionLevel = analyseConflict(clause, &backjumpClause, &clauseNumVariables);
        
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

        // Unit propagate this clause if it's a unit clause
        

        if (clauseNumVariables == 1) 
        {   
            unsigned int unitIndex;
            bool unitPolarity;
            for (int i = 0; i < numVariables; i++)
            {
                if (backjumpClause->variableInClause(i))
                {
                    unitIndex = i;
                    unitPolarity = backjumpClause->polarityOf(i);
                    break;
                }
            }
            unitPropagate(*backjumpClause, unitIndex, unitPolarity);
        }

        return true;
    }

    Solution CDCL::solve()
    {
        // Setup watched literals. Just choose the first two literals in the clause, fine for now
        for (unsigned int clauseIndex = 0; clauseIndex < numClauses; clauseIndex++)
        {
            // TODO: Propagate unit clauses here
            Clause& clause = *clauseSet[clauseIndex];
            int count = 0;
            for (unsigned int variableIndex = 0; variableIndex < numVariables; variableIndex++)
            {
                if (clause.variableInClause(variableIndex))
                {
                    std::set<Clause*>& watchedList = clause.polarityOf(variableIndex) ? p_positiveWatchList->at(variableIndex) : p_negativeWatchList->at(variableIndex);
                    watchedList.insert(&clause);
                    if (count == 1) break;
                    count++;
                }
            }
        }

        // Attempt pure literal elimination, keep applying rule until no changes
        //while (pureLiteral());

        // Keep applying rules until we have no conflicts and have assigned all literals
        while (true)
        {
            Clause* p_conflictClause = processPropagationQueue();
            // If nullptr, we have no conflicts and can either decide or return a model
            if (!p_conflictClause)
            {
                // Try deciding, if it returns false we found a model!
                if (!decide())
                {
                    // Satisfiable!
                    std::cout << "Model found! ";
                    printInterpretation(p_assignment->assignments);
                    std::cout << std::endl;
                    return SATISFIABLE; 
                }
            }
            else
            {
                // Attempt a backjump, and return unsatisfiable if it returns false
                if (!backjump(*p_conflictClause)) return UNSATISFIABLE;
            }
        }
    }
}