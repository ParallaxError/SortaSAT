//------------------------------
//- clause.cpp
//------------------------------

#include "clause.h"
#include <stdexcept>
#include <cmath>

namespace sat_solver 
{
    Clause::Clause(size_t numVariables, std::string& clauseString):
        polarities(numVariables),
        presentVariables(numVariables)
    {
        // Not a tautology by default
        tautological = false;
        locked = true;
        // Iterate over clauseString which is in DIMACS format. Copy characters until a space is encountered
        // When space found, add clause and its polarity to the bitsets. Terminate if 0 is encountered
        std::string buf;
        // Learnt from my mistake, when parsing a number like 10 don't accidentally terminate
        while ((clauseString[0] != '0') || (buf.length() != 0))
        {
            if (clauseString.length() == 0) throw std::invalid_argument("Clause string not in DIMACS format");
            if (clauseString[0] == ' ')
            {
                // Space encountered: Buffer contains a (hopefully) valid clause and its polarity. Update the bitsets accordingly
                int variable = std::stoi(buf);

                // We might just get a tautology, if both A and ~A are present thats one. Check if presentVariables already has this set?
                if (presentVariables.test(abs(variable) - 1)) 
                {
                    // Hope its a different polarity... 
                    // std::signbit gives NOT polarity: 0 if positive, 1 if negative
                    if (std::signbit(variable) == polarities.test(abs(variable) - 1))
                    {
                        // AWESOME! Don't need to worry about this then
                        tautological = true;
                        break;
                    }
                }
                presentVariables.set(abs(variable) - 1);
                presentVariableSet.insert(abs(variable) - 1);

                // Set polarity accordingly
                if (variable < 0) polarities.reset(abs(variable) - 1);
                else polarities.set(abs(variable) - 1);

                // Clear buffer
                buf.clear();
            }
            else buf.push_back(clauseString[0]);

            clauseString.erase(0, 1);
        }
    }

    Clause::Clause(size_t numVariables, std::set<int> variableSet):
        polarities(numVariables),
        presentVariables(numVariables)
    {
        tautological = false;
        locked = false;
        for (int variable : variableSet)
        {
            presentVariables.set(abs(variable) - 1);
            presentVariableSet.insert(abs(variable) - 1);
            if (variable > 0) polarities.set(variable - 1);
        }
    }

    // A bitset of size n represents an interpretation of n variables by having bits set to high for 1, low for 0 for each variable corresponding to a bit
    bool Clause::satisfiedBy(DynamicBitset& interpretation)
    {
        // Hope so
        // TODO: NEGLIGIBLE optimisation, but maybe remove this if I eliminate tautologies from all clause sets
        // if (tautological) return true;

        // Ensure same number of variables
        // if (interpretation.size() != presentVariables.size()) throw std::invalid_argument("Size of interpretation does not match size of clause");

        // To check if the interpretation is a model, we can do three bitwise operations
        // A bitwise xor followed by not: Bits will be high for each variable iff the polarity in interpretation matches the polarity in the clause
        // Bitwise and with presentVariables leaves only bits that are present in the clause. If any resulting bits are high, it is satisfied

        DynamicBitset bitSet = DynamicBitset(polarities);

        bitSet ^= interpretation;
        // TODO: Bad practice
        ~bitSet;
        bitSet &= presentVariables;
        return bitSet.any();
    }

    bool Clause::satisfiedBy(DynamicBitset& interpretation, DynamicBitset& mask)
    {
        // Hope so
        // TODO: NEGLIGIBLE optimisation, but maybe remove this if I eliminate tautologies from all clause sets
        // if (tautological) return true;

        // Ensure same number of variables
        // if (interpretation.size() != presentVariables.size()) throw std::invalid_argument("Size of interpretation does not match size of clause");

        // To check if the interpretation is a model, we can do three bitwise operations
        // A bitwise xor followed by not: Bits will be high for each variable iff the polarity in interpretation matches the polarity in the clause
        // Bitwise and with presentVariables leaves only bits that are present in the clause. If any resulting bits are high, it is satisfied

        DynamicBitset bitSet = DynamicBitset(polarities);

        bitSet ^= interpretation;
        // TODO: Bad practice
        ~bitSet;
        bitSet &= mask;
        bitSet &= presentVariables;
        return bitSet.any();
    }

    bool Clause::isTautology()
    {
        return tautological;
    }

    void Clause::flip(size_t pos)
    {
        polarities.flip(pos);
    }

    bool Clause::variableInClause(size_t pos)
    {
        return presentVariableSet.find(pos) != presentVariableSet.end();
    }

    bool Clause::polarityOf(size_t pos)
    {
        return polarities.test(pos);
    }

    bool Clause::isUnit()
    {
        // Call the accompanying function from DynamicBitset
        return presentVariables.isPowerOfTwo();
    }

    // Printing clauses for debug in the form e.g. 1 ∨ ¬3 ∨ 5
    std::ostream& operator<<(std::ostream &stream, Clause &v)
    {
        // Represent tautologies by T
        if (v.tautological)
        {
            stream << "T";
            return stream;
        }

        // Iterate over variables, check if present in clause, print with polarity if so
        // No disjunction before first clause so just use flag method
        bool first = true;
        for (size_t i = 0; i < v.presentVariables.size(); i++)
        {
            if (!v.presentVariables.test(i)) continue;
            if (!first) stream << " V ";
            
            if (!v.polarities.test(i)) stream << "~";
            stream << i + 1;

            first = false;
        }

        return stream;
    }

    std::vector<unsigned int> Clause::toVector()
    {
        std::vector<unsigned int> vec; 
        for (unsigned int i = 0; i < presentVariables.size(); i++)
        {
            if (presentVariables.test(i))
                vec.push_back(i);
        }

        return vec;
    }

    std::unordered_set<unsigned int>& Clause::getPresentVariables()
    {
        return presentVariableSet;
    }

    void Clause::lock()
    {
        locked = true;
    }

    void Clause::unlock()
    {
        locked = false;
    }

    bool Clause::isLocked()
    {
        return locked;
    }
}