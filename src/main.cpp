#include <iostream>
#include <string>
#include "clause.h"
#include "solvers/solver.h"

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

    Solver mySolver;
    mySolver.constructClauseSet();
    mySolver.printClauseSet();

    return 0;
}