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
    /**
     * @class Clause
     * @brief Represents a CNF formula, which comprises of a disjunction variables or their negations. The conjunction of clauses represents a CNF problem
     * 
     * @details
     * The polarity of any variable in a CNF clause can be one of three: Positive, negative or not present. Therefore, two bitsets with n variables are used for representation
     * One bitset dictates the polarity of variables that are either true or false. A second bitset has fields high if the variable is present and false otherwise
     * This allows for an exploitation of architectural bitwise operations to check satisfiability: 
     * A clause is satisfied if the result of ~(interpretation ^ polarities) & mask has any of its bits set
     * (interpretation ^ polarities) will have each bit low if the polarities match and high otherwise: Invert this to obtain a bitset representing polarity matches
     * The bitwise AND of this set with present variables yields a bitset representing which literals in the clause are true, any of these being true satisfies the disjunction
     * 
     */
    class Clause
    {
    public:
        /**
         * @brief Construct a new Clause object from a DIMACS clause string
         * 
         * @param numVariables Number of variables in the CNF problem
         * @param clauseString A clause string in DIMACS format: https://logic.pdmi.ras.ru/~basolver/dimacs.html
         */
        Clause(size_t numVariables, std::string& clauseString);

        /**
         * @brief Construct a new Clause object from a set of literals
         * 
         * @param numVariables Number of variables in the CNF problem
         * @param variableSet A set of literals where each literal is negative if negated and positive otherwise: The index of the variable is abs(literal) - 1
         */
        Clause(size_t numVariables, std::set<int> variableSet);

        /**
         * @brief Check if this clause is satisfied by a given interpretation
         * 
         * @param interpretation A bitset representing a complete interpretation and the polarities of the variables in that interpretation
         * @return true if satisfied
         * @return false otherwise
         */
        bool satisfiedBy(DynamicBitset& interpretation);

        /**
         * @brief Check if this clause is satisfied by a given incomplete interpretation
         * 
         * @param interpretation A bitset representing an incomplete interpretation and the polarities of the variables in that interpretation
         * @param mask A bitset representing which variables are defined in the interpretation: High if defined and low otherwise
         * @return true if satisfied
         * @return false otherwise
         */
        bool satisfiedBy(DynamicBitset& interpretation, DynamicBitset& mask);

        /**
         * @brief Returns true if a clause is tautological
         * 
         * @return true if the clause is valid: True in all interpretations
         * @return false otherwise
         */
        bool isTautology();

        // Used in algorithms such as GSAT and DPLL
        /**
         * @brief Returns true if a variable is present in the clause
         * 
         * @param pos Which variable to check
         * @return true if variable present
         * @return false otherwise
         */
        bool variableInClause(size_t pos);

        /**
         * @brief Get the polarity of a variable in the clause
         * 
         * @param pos Variable to check polarity of
         * @return true if the variable is not negated in the clause (positive polarity)
         * @return false if the variable is negated in the clause (negative polarity)
         */
        bool polarityOf(size_t pos);

        // Used in two watched literals
        /**
         * @brief Returns true if the clause contains exactly one variable
         * 
         * @return true if clause is unit
         * @return false otherwise
         */
        bool isUnit();

        /**
         * @brief Insert the clause's string representation to a stream
         * 
         * @details
         * The format of the written clause is similar to the DIMACS format, except negations are ~, clauses are separated with " V " and there is no 0 at the end
         * e.g. DIMACS -1 -3 2 0 is represented as "~1 V 2 V ~3"
         * 
         * @param stream Stream to insert into
         * @param v Object to insert representation of
         * @return std::ostream& Input stream reference
         */
        friend std::ostream& operator<<(std::ostream &stream, Clause &v);

        // Used in CDCL to iterate over reason clauses
        /**
         * @brief Get the Present Variables object: Set of variables in the clause
         * 
         * @return std::unordered_set<unsigned int>& Reference to the set of variables in the clause
         */
        std::unordered_set<unsigned int>& getPresentVariables();

        /**
         * @brief Mark a clause as locked: A locked clause in CDCL is one that has caused the propagation of a variable
         * 
         */
        void lock();

        /**
         * @brief Mark a clause as unlocked: A locked clause in CDCL is one that has caused the propagation of a variable
         * 
         */
        void unlock();

        /**
         * @brief Check if a clause is locked: A locked clause in CDCL is one that has caused the propagation of a variable
         * 
         * @return true if the clause is locked
         * @return false otherwise
         */
        bool isLocked();
    private:
        // Implementation: Two bitsets representing polarity of variables in the clause, and which variables are present
        /**
         * @brief A bitset with values set to 1 if the variable is not negated in the clause, 0 otherwise
         * 
         */
        DynamicBitset polarities;

        /**
         * @brief A bitset with values set to 1 if the variable is present in the clause, 0 otherwise
         * 
         */
        DynamicBitset presentVariables;

        // Alteration for CDCL: Unordered set contains variables present in the clause to allow O(1) lookup
        /**
         * @brief Unordered set of variables which occur in the clause
         * 
         */
        std::unordered_set<unsigned int> presentVariableSet;

        // Because sometimes we get lucky
        /**
         * @brief True if the clause is satisfied in every interpretation: If a variable occurs as both p and ~p in the clause
         * 
         */
        bool tautological;

        // Used for clause removal, locked clauses have caused a decision to be made
        /**
         * @brief True if the clause has caused a variable to be unit propagated in CDCL
         * 
         */
        bool locked;
    };
}

#endif