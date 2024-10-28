//------------------------------
//- solver.cpp
//------------------------------

#include "solver.h"
#include <stdexcept>
#include <string>
#include <iostream>

namespace sat_solver 
{
    // Read a DIMACS problem from the standard input and construct the clause set
    void Solver::constructClauseSet()
    {
        // Read lines from the standard input: If they correspond to comments, discard. Problem definition, allocate memory and set members. Clause, add it to set
        std::string line;
        unsigned int clauseCounter = 0; // To know which clause to write to in the set
        while(std::getline(std::cin, line))
        {
            if (line[0] == 'c') continue; // comment
            if (line[0] == 'p')
            {
                // Problem definition, we can discard the "p cnf " part
                line.erase(0, 6);
                // Split into number of variables and number of clauses
                std::string variablesString;
                while (line[0] != ' ') 
                {
                    variablesString.push_back(line[0]);
                    line.erase(0, 1);
                }
                line.erase(0, 1); // Leading space

                // Now use stoi to obtain the number of variables and clauses
                numVariables = std::stoi(variablesString);
                numClauses = std::stoi(line);

                // Create clause set, array of Clause*
                clauseSet = new Clause*[numClauses];
                continue;
            }

            // Problem line: Create clause from line
            clauseSet[clauseCounter] = new Clause(numVariables, line);
            clauseCounter++;
        }

        // Ensure we have read all clauses
        if (clauseCounter != numClauses) throw std::invalid_argument("Number of clauses defined in DIMACS problem does not match problem specification");
    }

    // For debugging reasons, just print each clause in the set and the number of clauses
    void Solver::printClauseSet()
    {
        std::cout << numVariables << " variables, " << numClauses << " clauses" << std::endl;
        for (size_t i = 0; i < numClauses; i++)
        {
            std::cout << *clauseSet[i] << std::endl;
        }
    }
}