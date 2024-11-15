#ifndef SAT_SOLVER_SOLVER_H_
#define SAT_SOLVER_SOLVER_H_

//------------------------------
//- solver.h
//------------------------------

#include "../clause.h"
#include <cstdlib>
#include <unordered_set>

namespace sat_solver
{
    // Possible return values from solving a SAT
    enum Solution {
        UNSATISFIABLE,
        SATISFIABLE,
        UNKNOWN
    };

    // Abstract class for a SAT solver
    // Reads a DIMACS CNF problem from the standard input and attempts to find its satisfiability
    class Solver
    {
    public:
        // Construct clause set from the standard input interpreted as a DIMACS problem
        void constructClauseSet();
        // TODO: Destructor

        // The main goal: The SAT problem. Returns UNSATISFIABLE, SATISFIABLE, UNKNOWN... children can decide how they want to tackle this
        virtual Solution solve() = 0;
        // For utility, printing out the current state of the clause set
        void printClauseSet();
        // Print an interpretation in a more readable format
        void printInterpretation(DynamicBitset& interpretation);
    protected:
        size_t numClauses;
        size_t numVariables;
        std::unordered_set<Clause*> clauseSet;
    };
}

#endif