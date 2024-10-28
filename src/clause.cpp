//------------------------------
//- clause.cpp
//------------------------------

#include "clause.h"
#include <stdexcept>

namespace sat_solver 
{
    Clause::Clause(size_t numVariables, std::string& clauseString):
        polarities(numVariables),
        presentVariables(numVariables)
    {
        // Iterate over clauseString which is in DIMACS format. Copy characters until a space is encountered
        // When space found, add clause and its polarity to the bitsets. Terminate if 0 is encountered
        std::string buf;
        while (clauseString[0] != '0')
        {
            if (clauseString.length() == 0) throw std::invalid_argument("Clause string not in DIMACS format");
            if (clauseString[0] == ' ')
            {
                // Space encountered: Buffer contains a (hopefully) valid clause and its polarity. Update the bitsets accordingly
                int variable = std::stoi(buf);
                presentVariables.set(abs(variable) - 1);

                // Set polarity accordingly
                if (variable < 0) polarities.reset(abs(variable) - 1);
                else polarities.set(abs(variable) - 1);

                // Clear buffer
                buf.clear();
            }

            buf.push_back(clauseString[0]);
            clauseString.erase(0, 1);
        }
    }

    // A bitset of size n represents an interpretation of n variables by having bits set to high for 1, low for 0 for each variable corresponding to a bit
    bool Clause::satisfiedBy(DynamicBitset interpretation)
    {
        // Ensure same number of variables
        if (interpretation.size() != presentVariables.size()) throw std::invalid_argument("Size of interpretation does not match size of clause");

        // To check if the interpretation is a model, we can do three bitwise operations
        // A bitwise xor followed by not: Bits will be high for each variable iff the polarity in interpretation matches the polarity in the clause
        // Bitwise and with presentVariables leaves only bits that are present in the clause. If any resulting bits are high, it is satisfied

        DynamicBitset bitSet = DynamicBitset(polarities);
        bitSet ^= interpretation;
        bitSet = ~bitSet;
        bitSet &= presentVariables;
        return bitSet.any();
    }

    // Printing clauses for debug in the form e.g. 1 ∨ ¬3 ∨ 5
    std::ostream& operator<<(std::ostream &stream, Clause &v)
    {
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
}