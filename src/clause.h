#ifndef SAT_SOLVER_CLAUSE_H_
#define SAT_SOLVER_CLAUSE_H_

//------------------------------
//- clause.h
//------------------------------

#include <cstddef>
#include <string>
#include <set>
#include <unordered_set>
#include "../lib/dynamic_bitset.h"

namespace sat_solver
{
    // Reprsents a CNF clause, set of variables with polarities connected by disjunctions
    // Primarily allows checking if an interpretation satisfies the clause
    class Clause
    {
    public:
        // Instantiate using a DIMACS clause string
        Clause(size_t numVariables, std::string& clauseString);
        // Instantiate from set of integers
        Clause(size_t numVariables, std::set<int> variableSet);

        // Check if this clause is satisfied by a given interpretation
        bool satisfiedBy(DynamicBitset& interpretation);
        bool satisfiedBy(DynamicBitset& interpretation, DynamicBitset& mask);

        // Used by solver for tautology elimination
        bool isTautology();

        // Used in algorithms such as GSAT and DPLL
        void flip(size_t pos);
        bool variableInClause(size_t pos);
        bool polarityOf(size_t pos);

        // Used in the two-watched literals approach to immediately propagate unit clauses
        bool isUnit();

        // Override printing for debug reasons
        friend std::ostream& operator<<(std::ostream &stream, Clause &v);

        // Used in CDCL to iterate over reason clauses
        std::vector<unsigned int> toVector();
        std::unordered_set<unsigned int>& getPresentVariables();

        void lock();
        void unlock();
        bool isLocked();
    private:
        // Implementation: Two bitsets representing polarity of variables in the clause, and which variables are present
        DynamicBitset polarities;
        DynamicBitset presentVariables;
        // Alteration for CDCL: Unordered set contains variables present in the clause to allow O(1) lookup
        std::unordered_set<unsigned int> presentVariableSet;

        // Because sometimes we get lucky
        bool tautological;
        // Used for clause removal, locked clauses have caused a decision to be made
        bool locked;
    };
}

#endif