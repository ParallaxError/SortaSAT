#ifndef SAT_SOLVER_CDCL_H_
#define SAT_SOLVER_CDCL_H_

//------------------------------
//- classical_dpll.h
//------------------------------

#include "../clause.h"
#include "classical_dpll.h"
#include <vector>

namespace sat_solver
{
    struct Reason
    {
        Clause* p_clause;
        unsigned int decisionLevel;
        Reason() { p_clause = nullptr; decisionLevel = 0; }
    };

    class CDCL : public Solver
    {
    public:
        CDCL(long long int seed);

        Solution solve() override;
    private:
        unsigned int decisionLevel;

        std::mt19937 gen;
        std::uniform_real_distribution<> dis;
        Assignment* p_assignment;

        // To find Unique Implication Points during backjumping, the clause that caused each literals propagation must be remembered in a vector
        // Each index of the vector corresponds to the literal being propagated
        std::vector<Reason> *p_reasons;
        
        // If assignment doesn't satisfy clause, last literal is undefined in assignment but all other literals are defined then add that literal to the assignment
        bool unitPropagate(Clause& clause);
        // If a literal only appears in one polarity, add it with that polarity and confirmed to assignment
        bool pureLiteral();
        // Add a random decision literal that is currently defined to the clause
        bool decide();
        // Returns true if clause is unsatisfiable with the current assignment and assignment has only confirmed assignments
        bool fail(Clause& clause);

        // If a clause is unsatisfiable with all literals defined, we instead try to non chronologically backjump to a more advanced state
        // This advanced state is obtained via lemma learning implemented with the same traversal as in MiniSAT
        // http://minisat.se/downloads/MiniSat.pdf Fig. 10 
        // Returns backtrack level
        unsigned int analyseConflict(Clause& conflictingClause, Clause** pp_outClause);
        bool backjump(Clause& clause);

        // Add a given clause, usually a learned backjump clause (lemma) to the clause set
        void learn(Clause* clause);
        // Forget clauses from the clause set based on heuristics. TODO: Research Bayardo and Schrag 1997, Goldberg and Novikov 2002
        bool forget();
    };
}

#endif