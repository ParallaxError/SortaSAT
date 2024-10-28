#ifndef SAT_SOLVER_CLAUSE_H_
#define SAT_SOLVER_CLAUSE_H_

//------------------------------
//- clause.h
//------------------------------

#include <cstddef>
#include <string>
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

        // Check if this clause is satisfied by a given interpretation
        bool satisfiedBy(DynamicBitset interpretation);

        // Override printing for debug reasons
        friend std::ostream& operator<<(std::ostream &stream, Clause &v);
    private:
        // Implementation: Two bitsets representing polarity of variables in the clause, and which variables are present
        DynamicBitset polarities;
        DynamicBitset presentVariables;
    };
}

#endif