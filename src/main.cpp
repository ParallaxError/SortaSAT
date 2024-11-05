#include <iostream>
#include <string>
#include "clause.h"
#include "solvers/cdcl.h"
//#include <windows.h>

using namespace sat_solver;

int main() {
    // For printing
    //SetConsoleOutputCP(CP_UTF8); 

    CDCL mySolver(0);
    //mySolver.printClauseSet();
    Solution result = mySolver.solve();

    if (result == UNSATISFIABLE) std::cout << "UNSATISFIABLE" << std::endl;
    else if (result == SATISFIABLE) std::cout << "SATISFIABLE" << std::endl;
    else std::cout << "UNKNOWN" << std::endl;

    /*
    std::string bitString("1111000000000000000000000000000000000000000000000000000000000000001111111111111111111111111111111111111111111111111111111111111111");
    DynamicBitset set(bitString);
    std::cout << set << std::endl;
    */

    return 0;
}