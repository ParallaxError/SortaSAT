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
    /**
     * @brief Possible satisfiability values for a CNF problem. Either SATISFIABLE, UNSATISFIABLE or UNKNOWN
     * 
     */
    enum Solution {
        UNSATISFIABLE,
        SATISFIABLE,
        UNKNOWN
    };

    /**
     * @brief Abstract class for a SAT solver
     * 
     * @details
     * This class is subclassed to create the solvers I explore for the project. It provides the utility to read DIMACS clause problems and populate the clause set
     * Utility to display the problem and an interpretation in the standard input are also provided
     * The class has a virtual "solve" method that must be overriden, and attempts to solve the given problem with a desired approach.
     * 
     */
    class Solver
    {
    public:
        /**
         * @brief Read a DIMACs CNF problem from the standard input and populate the internal clause set
         * 
         * @details
         * https://logic.pdmi.ras.ru/~basolver/dimacs.html
         * 
         */
        void constructClauseSet();

        /**
         * @brief Solve the CNF problem represented by clauseSet
         * 
         * @return Solution: UNSATISFIABLE if no model exists, SATISFIABLE (and optionally print a model) if it does and UNKNOWN for reasons such as timeout 
         */
        virtual Solution solve() = 0;
        
        /**
         * @brief Print the problem clause set (and any learnt clauses) to the standard output
         * 
         * @details
         * In my implementation, the format of the printed clause set starts with "x variables, y clauses\n". Each clause is then printed as a disjunction in its own line
         * 
         */
        void printClauseSet();
        
        /**
         * @brief Print an interpretation to the standard output
         * 
         * @details
         * Intepretations are printed as {(var index) ↦ 1/0, } e.g. {1 ↦ 1, 2 ↦ 0, 3 ↦ 1}
         * 
         * @param interpretation A bitset representing assignments, where a field being set high represents a variable being true and false otherwise
         */
        void printInterpretation(DynamicBitset& interpretation);
    protected:
        /**
         * @brief Number of clauses in the clause set, including both problem and learnt clauses
         * 
         */
        size_t numClauses;

        /**
         * @brief Number of variables in the problem
         * 
         */
        size_t numVariables;

        /**
         * @brief An std::unordered_set<Clause*> containing pointers to the clauses the solver must attempt to satisfy
         * 
         */
        std::unordered_set<Clause*> clauseSet;
    };
}

#endif