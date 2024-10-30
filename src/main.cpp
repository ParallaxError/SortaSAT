#include <iostream>
#include <string>
#include "clause.h"
#include "solvers/gsat.h"
#include <windows.h>

using namespace sat_solver;

int main() {
    /*
    std::random_device rd;

    DynamicBitset foo = DynamicBitset(4095, rd);
    DynamicBitset bar = DynamicBitset(74, rd);
    std::cout << "Foo = " << foo << std::endl;
    //std::cout << "bar = " << bar << std::endl;
    //std::cout << "xor = " << (foo ^= bar) << std::endl;
    */

    /*
    std::string clauseString = "1 -2 3 0";
    Clause fooClause = Clause(3, clauseString);
    DynamicBitset fooInterp = DynamicBitset("010");
    std::cout << "Clause " << fooClause << std::endl;
    std::cout << "Interpretation " << fooInterp << std::endl;
    std::cout << "Interpretation models clause? " << fooClause.satisfiedBy(fooInterp) << std::endl;
    */

    // For printing
    SetConsoleOutputCP(CP_UTF8); 

    GSAT mySolver(100, 100, 0.5, 1);
    mySolver.printClauseSet();
    Solution result = mySolver.solve();

    if (result == UNSATISFIABLE) std::cout << "Result: UNSATISFIABLE" << std::endl;
    else if (result == SATISFIABLE) std::cout << "Result: SATISFIABLE" << std::endl;
    else std::cout << "Result: UNKNOWN" << std::endl;

    return 0;
}