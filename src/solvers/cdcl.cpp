//------------------------------
//- cdcl.cpp
//------------------------------

#include "cdcl.h"
#include <iostream>
#include <algorithm>
#include <iterator>
#include <set>

namespace sat_solver
{
    CDCL::CDCL(long long int seed, double bumpAmount, double decayFactor) :
        gen(seed), dis(0.0, 1.0)
    {
        this->bumpAmount = bumpAmount;
        this->decayFactor = decayFactor;

        constructClauseSet();
        p_activities = new std::vector< double >(numVariables, 0.0);

        p_assignment = new Assignment(numVariables);
        p_reasons = new std::vector<Reason>(numVariables);
        p_propagationQueue = new std::queue<int>();
        p_watchedLiterals = new std::unordered_map< Clause*, std::pair<int, int> >();

        p_positiveWatchList = new std::vector< std::unordered_set<Clause*> >(numVariables);
        p_negativeWatchList = new std::vector< std::unordered_set<Clause*> >(numVariables);

        p_lbdValues = new std::unordered_map< Clause*, int >();

        decisionLevel = 0;
        failState = false;
    }

    CDCL::~CDCL()
    {
        delete p_activities;
        delete p_assignment;
        delete p_reasons;
        delete p_propagationQueue;
        delete p_watchedLiterals;
        delete p_positiveWatchList;
        delete p_negativeWatchList;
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
            reason->lock();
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
            std::unordered_set<Clause*>& copy = (literal > 0) ? p_negativeWatchList->at(literal - 1) : p_positiveWatchList->at(-literal - 1);
            for (Clause* p_clause : copy)
            {
                // Attempt propagation: Report if we have a conflict
                unsigned int index = (literal > 0) ? literal - 1 : -literal - 1;
                if (!unitPropagate(*p_clause, index, literal > 0))
                {
                    // Conflict found: Empty the queue and return this as the conflict clause
                    while(!p_propagationQueue->empty()) p_propagationQueue->pop();
                    return p_clause;
                }
            }
        }

        return nullptr;
    }

    // Returns true if unit propagation occurs and false otherwise
    bool CDCL::unitPropagate(Clause& clause, unsigned int index, bool polarity)
    {
        // Get the other watched literal, and swap it so the first literal is this one
        unsigned int otherWatchedLiteralIndex;
        unsigned int otherWatchedLiteralPolarity;

        std::pair<int, int>& watchedLiterals = p_watchedLiterals->at(&clause);
        if ((abs(watchedLiterals.first) - 1) != index)
            std::swap(watchedLiterals.first, watchedLiterals.second);

        otherWatchedLiteralIndex = abs(watchedLiterals.second) - 1;
        otherWatchedLiteralPolarity = watchedLiterals.second > 0;

        if (clause.polarityOf(otherWatchedLiteralIndex) != otherWatchedLiteralPolarity) return true;

        // Attempt to replace the watched literal
        bool alternativeLiteralFound = false;
        unsigned int alternativeLiteralIndex;
        for (unsigned int j : clause.getPresentVariables())
        {
            if (j == index || j == otherWatchedLiteralIndex) continue;
            if (((!p_assignment->definedInAssignment.test(j)) || (p_assignment->assignments.test(j) == clause.polarityOf(j)))) // Potential alternative is either undefined or true in the clause
            {
                alternativeLiteralFound = true;
                alternativeLiteralIndex = j;
                break;
            }
        }

        // Don't unit propagate, we can switch the watched literal to this new one
        if (alternativeLiteralFound)
        {
            std::unordered_set<Clause*>& newWatchersList = clause.polarityOf(alternativeLiteralIndex) ? p_positiveWatchList->at(alternativeLiteralIndex) : p_negativeWatchList->at(alternativeLiteralIndex);
            newWatchersList.insert(&clause);

            // Remove this clause from the current literals watchers set
            std::unordered_set<Clause*>& watchersList = clause.polarityOf(index) ? p_negativeWatchList->at(index) : p_positiveWatchList->at(index);
            watchersList.erase(&clause);

            // Set the watched literals of this clause accordingly
            p_watchedLiterals->at(&clause).first = clause.polarityOf(alternativeLiteralIndex) ? alternativeLiteralIndex + 1 : -(alternativeLiteralIndex + 1);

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

            return setVariable(otherWatchedLiteralIndex, otherWatchedLiteralPolarity, false, &clause);
        }
    }

    bool CDCL::pureLiteral()
    {
        /*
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
                    */
    }

    // Updates the decision level after choosing a variable
    bool CDCL::decide()
    {   
        if (p_assignment->definedInAssignment.all()) return false;

        int decision = -1;
        double maxActivity = -1.0;
        for (unsigned int i = 0; i < numVariables; i++)
        {
            if (!p_assignment->definedInAssignment.test(i)) 
            {
                if (p_activities->at(i) > maxActivity)
                {
                    maxActivity = p_activities->at(i);
                    decision = i;
                }
            }
        }

#ifdef DEBUG
        std::cout << "Applying rule decision to variable ";
        if (!p_assignment->assignments.test(decision)) std::cout << "~";
        std::cout << decision + 1;
        std::cout << ", level " << decisionLevel << std::endl;
#endif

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
        // Get the Literal Block Distance value of the clause; the number of different decision levels in the clause and bump activities
        std::unordered_set<unsigned int> uniqueLevels;
        for (unsigned int variableIndex : clause->getPresentVariables())
        {
            p_activities->at(variableIndex) += bumpAmount;
            uniqueLevels.insert(p_reasons->at(variableIndex).decisionLevel);
        }

        // Don't add clauses where LBD is greater than 8, they are likely useless
        if (uniqueLevels.size() > 8) return;

        // Insert LBD
        p_lbdValues->insert({ clause, uniqueLevels.size() });

#ifdef DEBUG
        std::cout << "Learning " << clause << std::endl;
#endif
        clauseSet.insert(clause);
        numClauses++;

        // Watch two literals in this new clause
        if (clause->isUnit())
            {
                for (unsigned int variableIndex : clause->getPresentVariables())
                {
                    setVariable(variableIndex, clause->polarityOf(variableIndex), false, clause);
                    break;
                }
            }
            else
            {
                p_watchedLiterals->insert({ clause, std::pair<int, int>() });
                int count = 0;
                for (unsigned int variableIndex = 0; variableIndex < numVariables; variableIndex++)
                {
                    if (clause->variableInClause(variableIndex))
                    {
                        std::unordered_set<Clause*>& watchedList = clause->polarityOf(variableIndex) ? p_positiveWatchList->at(variableIndex) : p_negativeWatchList->at(variableIndex);
                        watchedList.insert(clause);
                        // Insert into watched literals list
                        if (count == 0)
                        {
                            if (clause->polarityOf(variableIndex)) p_watchedLiterals->at(clause).first = variableIndex + 1;
                            else p_watchedLiterals->at(clause).first = -(variableIndex + 1);
                        }
                        else
                        {
                            if (clause->polarityOf(variableIndex)) p_watchedLiterals->at(clause).second = variableIndex + 1;
                            else p_watchedLiterals->at(clause).second = -(variableIndex + 1);
                        } 

                        count++;
                        if (count == 2) break;
                    }
                }
            }
    }

    // Return to decision level 0
    void CDCL::restart()
    {
        while (!p_assignment->assignmentOrder.empty()) 
        {
            unsigned int index = p_assignment->assignmentOrder.top();

            if (p_reasons->at(index).decisionLevel == 0) break;
            
            p_assignment->assignmentOrder.pop();
            p_assignment->annotations.reset(index);
            p_assignment->definedInAssignment.reset(index);
            p_assignment->assignments.reset(index);

            p_reasons->at(index).decisionLevel = 0;
            if (p_reasons->at(index).p_clause) p_reasons->at(index).p_clause->unlock();
            p_reasons->at(index).p_clause = nullptr;
        }

        while (!p_propagationQueue->empty()) p_propagationQueue->pop();
        decisionLevel = 0;
    }

    unsigned int CDCL::luby(unsigned int i)
    {
        int k = 1;
        while ((1 << (k - 1)) < i) k++;
        if (i == (1 << (k - 1))) return 1 << (k - 1);
        return luby(i - (1 << (k - 2)));
    }

    // https://homepage.cs.uiowa.edu/~tinelli/papers/NieOT-JACM-06.pdf page 8-11 describes the conflict graph and finding the Unique Implication Point
    unsigned int CDCL::analyseConflict(Clause& conflictingClause, std::set<int>* outClauseSet, int* outUniqueImplicationPoint)
    {
        unsigned int counter = 0, level = 0, current;
        DynamicBitset seen(numVariables);
        Clause* reason = &conflictingClause;

        // Copy assignments order
        std::stack<unsigned int> assignmentOrderCopy(p_assignment->assignmentOrder);

        do
        {
            for (unsigned int variable : reason->getPresentVariables())
            {
                if (!seen.test(variable))
                {
                    seen.set(variable);
                    if (p_reasons->at(variable).decisionLevel == decisionLevel)
                        counter++;
                    else if (p_reasons->at(variable).decisionLevel > 0)
                    {
                        if (p_assignment->assignments.test(variable)) outClauseSet->insert(-(variable + 1));
                        else outClauseSet->insert(variable + 1);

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

        if (p_assignment->assignments.test(current)) { outClauseSet->insert(-(current + 1)); *outUniqueImplicationPoint = -(current + 1); }
        else { outClauseSet->insert(current + 1); *outUniqueImplicationPoint = current + 1; }

        return level;
    }

    bool CDCL::backjump(Clause& clause)
    {
        // Must have a decision literal
        if (decisionLevel == 0) return false;

        // Find the reason for the the conflict and find how far back to backjump
        int clauseNumVariables;
        std::set<int> newClauseLiterals;
        int uniqueImplicationPoint;
        unsigned int newDecisionLevel = analyseConflict(clause, &newClauseLiterals, &uniqueImplicationPoint);
        
        // Undo assignments until we reach the new decisionLevel
        while (!p_assignment->assignmentOrder.empty()) 
        {
            unsigned int index = p_assignment->assignmentOrder.top();
            decisionLevel = p_reasons->at(index).decisionLevel;

            if (decisionLevel <= newDecisionLevel) break;
            
            p_assignment->assignmentOrder.pop();
            p_assignment->annotations.reset(index);
            p_assignment->definedInAssignment.reset(index);
            p_assignment->assignments.reset(index);

            p_reasons->at(index).decisionLevel = 0;
            if (p_reasons->at(index).p_clause) p_reasons->at(index).p_clause->unlock();
            p_reasons->at(index).p_clause = nullptr;
        }

        // If our trail is now empty, we have backtracked to decision level 0
        if (p_assignment->assignmentOrder.empty()) decisionLevel = 0;

        // Create the backjump clause
        Clause* backjumpClause = new Clause(numVariables, newClauseLiterals);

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
            std::cout << ", backjump clause " << *backjumpClause << " to decision level " << decisionLevel << std::endl;

        }
#endif
        // Negate the unique implication point
        setVariable(abs(uniqueImplicationPoint) - 1, uniqueImplicationPoint > 0, false, backjumpClause);

        // Learn clause
        learn(backjumpClause);

        return true;
    }

    Solution CDCL::solve()
    {
        // Setup watched literals. Just choose the first two literals in the clause, fine for now
        for (Clause* p_clause : clauseSet)
        {
            Clause& clause = *p_clause;

            // Immediately propagate unit clauses
            if (clause.isUnit())
            {
                for (unsigned int variableIndex : clause.getPresentVariables())
                {
#ifdef DEBUG
                        std::cout << "Applying rule unit propagation to clause ";
                        std::cout << clause;
                        std::cout << " for variable ";
                        if (!clause.polarityOf(variableIndex)) std::cout << "~";
                        std::cout << variableIndex + 1 << std::endl;
#endif
                    // Level 0 conflict encountered, clause set is unsatisfiable
                    if (!setVariable(variableIndex, clause.polarityOf(variableIndex), false, &clause))
                    {
                        return UNSATISFIABLE;
                    }
                    break;
                }
            }
            else
            {
                p_watchedLiterals->insert({ &clause, std::pair<int, int>() });
                int count = 0;
                for (unsigned int variableIndex = 0; variableIndex < numVariables; variableIndex++)
                {
                    if (clause.variableInClause(variableIndex))
                    {
                        std::unordered_set<Clause*>& watchedList = clause.polarityOf(variableIndex) ? p_positiveWatchList->at(variableIndex) : p_negativeWatchList->at(variableIndex);
                        watchedList.insert(&clause);
                        // Insert into watched literals list
                        if (count == 0)
                        {
                            if (clause.polarityOf(variableIndex)) p_watchedLiterals->at(&clause).first = variableIndex + 1;
                            else p_watchedLiterals->at(&clause).first = -(variableIndex + 1);
                        }
                        else
                        {
                            if (clause.polarityOf(variableIndex)) p_watchedLiterals->at(&clause).second = variableIndex + 1;
                            else p_watchedLiterals->at(&clause).second = -(variableIndex + 1);
                        } 

                        count++;
                        if (count == 2) break;
                    }
                }
            }
        }

        // Attempt pure literal elimination, keep applying rule until no changes
        //while (pureLiteral());

        // Keep applying rules until we have no conflicts and have assigned all literals
        // Trying out luby restarts
        unsigned int conflicts = 0;
        unsigned int restartInterval = 1;
        unsigned int lubyIndex = 1;

        while (true)
        {
            // Luby restart if needed
            if (conflicts >= restartInterval)
            {
                // Increase the restart interval as dictated by the luby sequence
                restart();
                lubyIndex++;
                restartInterval = 1 * luby(lubyIndex);
                conflicts = 0;
            }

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
                conflicts++;
                // Attempt a backjump, and return unsatisfiable if it returns false
                if (!backjump(*p_conflictClause)) { std::cout << numClauses << std::endl; return UNSATISFIABLE; }
                // Decay variable activities
                for (double& activity : *p_activities)
                    activity *= decayFactor;

                // Delete all conflict clauses with a high LBD every n conflicts
                if (conflicts % 370 == 0)
                {
                    for (auto it = p_lbdValues->cbegin(); it != p_lbdValues->cend(); )
                    {
                        // Don't erase locked clauses
                        if (!it->first->isLocked())
                        {
                            // Erase all Luby > 2. TODO: Magic number
                            if (it->second > 2)
                            {
                                // Delete clause from all relevant structures
                                for (auto& watchers : *p_positiveWatchList)
                                    watchers.erase(it->first);
                                for (auto& watchers : *p_negativeWatchList)
                                    watchers.erase(it->first);

                                // Delete from watched literals list
                                p_watchedLiterals->erase(it->first);

                                // Delete from clause set
                                clauseSet.erase(it->first);
                                numClauses--;
                                delete it->first;

                                // Finally remove from LBD map
                                it = p_lbdValues->erase(it);
                            }
                            else
                            {
                                it++;
                            }
                        }
                        else
                        {
                            it++;
                        }
                    }
                }
            }
        }
    }
}