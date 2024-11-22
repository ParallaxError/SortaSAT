#ifndef SAT_SOLVER_CLASSICAL_DPLL_H_
#define SAT_SOLVER_CLASSICAL_DPLL_H_

//------------------------------
//- classical_dpll.h
//------------------------------

#include "../clause.h"
#include "solver.h"
#include <cstdlib>
#include <cmath>
#include <stack>

namespace sat_solver
{
    /**
     * @brief Represents a (potentially partial) assignment in the DPLL algorithm
     * 
     * @details
     * An assignment contains 3 bitsets for the polarities of assigned variables, whether a variable is defined in the assignment and one that shows if a variable was decided or unit propagated
     * Additionally, an std::stack<unsigned int> represents the order variables were added to the assignment
     * 
     */
    struct Assignment 
    {
        /**
         * @brief Bitset representing the polarities of variables in the assignment
         * 
         */
        DynamicBitset assignments;

        /**
         * @brief Bitset where fields are high if the variable at that index is defined in the assignment
         * 
         */
        DynamicBitset definedInAssignment;

        /**
         * @brief Bitset where fields are high if the variable was added to the assignment from decision, and low if it was from unit propagation
         * 
         */
        DynamicBitset annotations;

        /**
         * @brief std::stack<unsigned int> where the top of the stack is the most recently assigned variable
         * 
         */
        std::stack<unsigned int> assignmentOrder;

        /**
         * @brief Construct a new Assignment object
         * 
         * @param numVariables Number of variables in the CNF problem
         */
        Assignment(unsigned int numVariables) : assignments(numVariables), definedInAssignment(numVariables), annotations(numVariables) {}
    };

    // Implements the same rules and optimisations taught in the DPLL algorithm of week 4
    /**
     * @brief The Davis–Putnam–Logemann–Loveland (DPLL) algorithm is a SAT algorithm that works similar to the splitting algorithmn but also incorporates unit propagation
     * @brief https://en.wikipedia.org/wiki/DPLL_algorithm
     * 
     * @details
     * The implementation of the Classical DPLL algorithm here is the same as the one described in Section 2.3 of https://homepage.cs.uiowa.edu/~tinelli/papers/NieOT-JACM-06.pdf
     * The algorithm described there views DPLL as a series of state transitions, and said transitions are implemented here. They are as follows
     * - unitPropagate: If a clause has all but 1 variable defined, update assignment to add this variable (with the polarity in the clause) without an annotation
     * - pureLiteral(): If a literal appears in the clause set but its complement does not, remove all clauses containing the literal from the set
     * - decide(): If neither of the two previous rules are applicable, choose a random variable to assign
     * - fail(): If the assignment contains no decision literals and a conflict occurs, return unsatisfiable as the clause set is not solvable
     * - backtrack(): If a conflict occurs, undo all assignments until the last decision literal and flip the decision literal
     * 
     */
    class ClassicalDPLL : public Solver
    {
    public:
        /**
         * @brief Construct a new Classical DPLL solver
         * 
         * @param seed Random seed for choosing decision literals
         */
        ClassicalDPLL(long long int seed);

        /**
         * @brief Solve the problem clause set with the DPLL algorithm with no optimisations
         * 
         * @return Solution: SATISFIABLE if model found, UNSATISFIABLE if a level 0 conflict occurs
         */
        Solution solve() override;
    private:
        /**
         * @brief Random number generator as a random decision heuristic
         * 
         */
        std::mt19937 gen;
        
        /**
         * @brief Generates floats between 0 and 1
         * 
         */
        std::uniform_real_distribution<> dis;

        /**
         * @brief The current assignment "state" in the algorithm
         * 
         */
        Assignment* p_assignment; 

        // State transitions: Return true if transition applied
        /**
         * @brief If a clause is unsatisfied and only one literal is undefined in it, that literal's variable is assigned the literals polarity in the assignment
         * 
         * @param clause The clause to attempt propagation for
         * @return true if unit propagation occurs
         * @return false otherwise
         */
        bool unitPropagate(Clause& clause);
        
        /**
         * @brief If a literal occurs with only one polarity, it is added to the assignment with that polarity
         * 
         * @return true if a pure literal is added to the assignment
         * @return false otherwise
         */
        bool pureLiteral();

        /**
         * @brief Assign a random variable in the assignment with a completely random and uniform heuristic
         * 
         * @return true if an unassigned variable was assigned
         * @return false if all variables are already assigned
         */
        bool decide();
        /**
         * @brief Check if the given clause is a conflict clause, and if so if there are no decision literals we can flip
         * 
         * @param clause Potential conflict clause
         * @return true if clause is conflicting and there are no decision literals, the problem is then unsatisfiable
         * @return false otherwise
         */
        bool fail(Clause& clause);

        /**
         * @brief If the given clause is a conflict clause, undoes propagations until we are at the last decision literal
         * 
         * @param clause Potential conflict clause
         * @return true if backtracking occurs
         * @return false otherwise
         */
        bool backtrack(Clause& clause);
    };
}

#endif