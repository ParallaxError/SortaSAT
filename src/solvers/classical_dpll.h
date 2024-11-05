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
    // Represents an assignment of variables (interpretation) in DPLL
    // A variable can either be undefined, a decision literal or confirmed in an assignment: represented with 3 bitsets
    struct Assignment 
    {
        DynamicBitset assignments;
        DynamicBitset definedInAssignment;
        DynamicBitset annotations;
        std::stack<unsigned int> assignmentOrder; // Order in which 

        Assignment(unsigned int numVariables) : assignments(numVariables), definedInAssignment(numVariables), annotations(numVariables) {}
    };

    // Classical DPLL algorithm as described in Section 2.3 of https://homepage.cs.uiowa.edu/~tinelli/papers/NieOT-JACM-06.pdf
    // Implements the same rules and optimisations taught in the DPLL algorithm of week 4
    class ClassicalDPLL : public Solver
    {
    public:
        ClassicalDPLL(long long int seed);

        Solution solve() override;
    private:
        std::mt19937 gen;
        std::uniform_real_distribution<> dis;
        Assignment* p_assignment; // Maybe under-descriptive, but its just the current assignment we're trying in DPLL

        // State transitions: Return true if transition applied
        // If assignment doesn't satisfy clause, last literal is undefined in assignment but all other literals are defined then add that literal to the assignment
        bool unitPropagate(Clause& clause);
        // If a literal only appears in one polarity, add it with that polarity and confirmed to assignment
        bool pureLiteral();
        // Add a random decision literal that is currently defined to the clause
        bool decide();
        // Returns true if clause is unsatisfiable with the current assignment and assignment has only confirmed assignments
        bool fail(Clause& clause);
        // If a clause is unsatisfiable with the given interpretation but there is a decision literal, try to flip it and keep evaluating
        bool backtrack(Clause& clause);
    };
}

#endif