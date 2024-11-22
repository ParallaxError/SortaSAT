#include <iostream>
#include "solvers/cdcl.h"

using namespace sat_solver;

int main() 
{
    CDCL mySolver;
    Solution result = mySolver.solve();

    if (result == UNSATISFIABLE) std::cout << "UNSATISFIABLE" << std::endl;
    else if (result == SATISFIABLE) std::cout << "SATISFIABLE" << std::endl;
    else std::cout << "UNKNOWN" << std::endl;

    return 0;
}