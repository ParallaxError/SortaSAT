#ifndef SAT_SOLVER_CDCL_H_
#define SAT_SOLVER_CDCL_H_

//------------------------------
//- classical_dpll.h
//------------------------------

#include "../clause.h"
#include "classical_dpll.h"
#include <vector>
#include <queue>
#include <unordered_set>
#include <unordered_map>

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
        CDCL(long long int seed, double bumpAmount, double decayFactor);
        ~CDCL();

        Solution solve() override;
    private:
        unsigned int decisionLevel;
        bool failState; // If this is high... that's unsatisfiable.

        std::mt19937 gen;
        std::uniform_real_distribution<> dis;
        Assignment* p_assignment;

        // To find Unique Implication Points during backjumping, the clause that caused each literals propagation must be remembered in a vector
        // Each index of the vector corresponds to the literal being propagated
        std::vector<Reason> *p_reasons;

        // Propagation of literals in a recursive fashion is prone to a LOT of memory clashes since further calls down the stack may alter the watch list
        // Instead, propagate literal in a queue during the solving loop. -1 represents index 0, polarity -1 and 1 represents index 0, polarity 1
        std::queue<int> *p_propagationQueue;

        // The two-watched literal scheme https://haz-tech.blogspot.com/2010/08/whos-watching-watch-literals.html?m=1 is implemented for fast unit propagation
        // Store a list of clauses for which each literal is being watched: A literal can be either a positive or negative variable
        std::unordered_map< Clause*, std::pair<int, int> >* p_watchedLiterals;
        std::vector< std::unordered_set<Clause*> > *p_positiveWatchList;
        std::vector< std::unordered_set<Clause*> > *p_negativeWatchList;

        // Used for Variable State Independent Decaying Sum
        std::vector< double >* p_activities;
        double bumpAmount;
        double decayFactor;

        // https://univ-artois.hal.science/hal-03299473/file/preprint.pdf
        std::unordered_map< Clause*, int >* p_lbdValues;

        // Set/reset a variable in the assignment, and accordingly unit propagate if needed
        bool setVariable(unsigned int index, bool polarity, bool decision, Clause* reason);
        // Process the current propaation queue and if a conflict occurs, return the conflict clause
        Clause* processPropagationQueue();

        // If assignment doesn't satisfy clause, last literal is undefined in assignment but all other literals are defined then add that literal to the assignment
        bool unitPropagate(Clause& clause, unsigned int index, bool polarity);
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
        unsigned int analyseConflict(Clause& conflictingClause, std::set<int>* outClauseSet, int* outUniqueImplicationPoint);
        bool backjump(Clause& clause);

        // Add a given clause, usually a learned backjump clause (lemma) to the clause set
        void learn(Clause* clause);
        // Forget clauses from the clause set based on heuristics. TODO: Research Bayardo and Schrag 1997, Goldberg and Novikov 2002
        bool forget();
        // Random restarts: Use a desired heuristic in solve to decide when. Just jumps back to decision level 0
        void restart();

        // Luby restarts! https://www.cs.cmu.edu/~mheule/publications/rapid.pdf
        unsigned int luby(unsigned int i);
    };
}

#endif