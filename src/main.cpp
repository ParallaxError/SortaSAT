#include <iostream>
#include <string>
#include "clause.h"
#include "solvers/cdcl.h"
//#include <windows.h>

using namespace sat_solver;

int main() {
    // For printing
    //SetConsoleOutputCP(CP_UTF8); 

    CDCL mySolver(0, 1.0, 0.97);
    //mySolver.printClauseSet();
    Solution result = mySolver.solve();

    if (result == UNSATISFIABLE) std::cout << "UNSATISFIABLE" << std::endl;
    else if (result == SATISFIABLE) std::cout << "SATISFIABLE" << std::endl;
    else std::cout << "UNKNOWN" << std::endl;

    return 0;
}