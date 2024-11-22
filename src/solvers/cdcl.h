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
    /**
     * @brief Simple struct to pack a "reason" a variable was assigned: The decision level it was assigned at and, if propagated, the clause that caused the propagation
     * 
     */
    struct Reason
    {
        /**
         * @brief Clause that caused this variable to be propagted: nullptr if it is a decision literal
         * 
         */
        Clause* p_clause;
        /**
         * @brief Decision level the variable was assigned at
         * 
         */
        unsigned int decisionLevel;
        /**
         * @brief Construct a new Reason object
         * 
         */
        Reason() { p_clause = nullptr; decisionLevel = 0; }
    };

    /**
     * @brief This class is the most optimised implementation for my solver. It implements the DPLL algorithm with a few optimisations, notably CDCL https://en.wikipedia.org/wiki/Conflict-driven_clause_learning
     * 
     * @details
     * A variety of different optimisations and heuristics are employed by this solver to minimise runtime for the given test cases. First of which being CDCL
     * 
     * - CDCL https://users.aalto.fi/~tjunttil/2020-DP-AUT/notes-sat/cdcl.html
     *  - Conflict Driven Clause Learning is a technique where the reasons for conflicts are analysed to generate influential clauses. These clauses can be propagated to avoid exponential branching
     *  - The clauses are generated using the 1-UIP method. A path is drawn from the conflict clause's literals to the decision literal through the "trail", treating the reasons vector like a linked list
     *  - The literal which is common for all paths from the decision literal to the conflict clause is the Unique Implication Point; all variables to the left of this are added as a learnt clause
     * 
     * - Two watched literals https://haz-tech.blogspot.com/2010/08/whos-watching-watch-literals.html?m=1
     *  - This is a lazy data structure that can be used for efficient unit propagation. Each non unit clause has two literals assigned as its "watched literals"
     *  - When a variable is assigned, all the clauses that watch the opposite polarity of its assignment are evaluated
     *      - If the clause is satisfied, we may ignore it
     *      - Otherwise, if a variable exists that is undefined and not watched, we move the watched literal over to this one
     *      - If neither of these apply, the other watched literal in the clause is the only unassigned variable in a falsified clause and therefore must be unit propagated
     * 
     * - VSIDS https://en.wikipedia.org/wiki/Boolean_satisfiability_algorithm_heuristics#Variable_State_Independent_Decaying_Sum
     *  - An extremely simple but effective decision heuristic that assigns all variables an "activity" score: A non negative double value
     *  - The highest activity variable is chosen when deciding what variable to assign
     *  - When a variable is involved in a conflict, a set number is added to its score: the "bump" amount. 
     *  - All variables have their scores multiplied by a number under 1 to decrease them after a conflict, the "decay factor"
     * 
     * - Luby restarts https://www.cs.cmu.edu/~mheule/publications/rapid.pdf
     *  - Luby restarts are a restart heuristic determined by the Luby sequence: A sequence that follows "1, 1, 2, 1, 1, 2, 4, 1, 1, 2, 4, 8, 1..."
     *  - This means restarts happen frequently at the start of the search resulting in some early learnt clauses and clause activity
     *  - However restarts become more and more infrequent, which is good as later on in the search we don't want to restart during a promising run
     * 
     * - LBD deletion https://univ-artois.hal.science/hal-03299473/file/preprint.pdf
     *  - LBD (Literal Block Distance) is a heuristic defined as the number of different decision levels of the variables in the clause
     *  - Clauses with a lower number of unique decision levels are more helpful for the solver and are less likely to be deleted
     *  - Clauses with a higher LBD are either immediately deleted or deleted every n conflicts to reduce overhead for memory and propagation
     * 
     */
    class CDCL : public Solver
    {
    public:
        /**
         * @brief Construct a new CDCL object
         * 
         */
        CDCL();

        /**
         * @brief Destroy the CDCL object
         * 
         */
        ~CDCL();

        /**
         * @brief Solve the CNF problem using the DPLL algorithm with the 2 watched literals scheme along with the described optimisations
         * 
         * @return Solution: SATISFIABLE if a model is found, UNSATISFIABLE if no model exists
         */
        Solution solve() override;
    private:
        /**
         * @brief The number of decisions made til this point since the last restart. Will also decrement upon backjumping
         * 
         */
        unsigned int decisionLevel;

        /**
         * @brief Current assignment in the algorithm
         * 
         */
        Assignment* p_assignment;

        /**
         * @brief Contains the clause that caused each literals propagation and its decision level. The indices of the vector correspond to variable indices
         * 
         * @details
         * Used for finding Unique Implication Points with MinISAT's algorithm
         * 
         */
        std::vector<Reason> *p_reasons;

        /**
         * @brief Contains a queue of literals to propagate. -1 represents index 0, polarity -1 and 1 represents index 0, polarity 1 for example
         * 
         * @details
         * Propagation of literals in a recursive fashion is prone to a LOT of memory clashes since further calls down the stack may alter the watch list so this queue is used instead
         * 
         */
        std::queue<int> *p_propagationQueue;

        /**
         * @brief Maps from clauses to the two literals that are watched in that clause. Map only contains non-unit clause*s as keys
         * 
         */
        std::unordered_map< Clause*, std::pair<int, int> >* p_watchedLiterals;

        /**
         * @brief Vector of sets where each set is the set of clauses that watch p, where p is the variable whose index is the index of the set
         * 
         */
        std::vector< std::unordered_set<Clause*> > *p_positiveWatchList;

        /**
         * @brief Vector of sets where each set is the set of clauses that watch ~p, where p is the variable whose index is the index of the set
         * 
         */
        std::vector< std::unordered_set<Clause*> > *p_negativeWatchList;

        /**
         * @brief Contains the activities for each variable with VSIDS
         * 
         */
        std::vector< double >* p_activities;

        /**
         * @brief Maps a clause to its LBD value: The number of distinct decision levels of the variables in the clause
         * 
         */
        std::unordered_map< Clause*, int >* p_lbdValues;

        /**
         * @brief Assign a variable in our current assignment, as well as enqueue it for unit propagation
         * 
         * @param index Index of the variable to assign
         * @param polarity Polarity to assign to the variable
         * @param decision True if this is a decision variable, false otherwise
         * @param reason The clause that caused this variables propagation or nullptr if it is a decision literal
         * @return true if the variable is unassigned or has been assigned with the same polarity
         * @return false if the variable has been assigned with a different polarity, therefore implying a conflict has occured
         */
        bool setVariable(unsigned int index, bool polarity, bool decision, Clause* reason);

        /**
         * @brief Process the current propaation queue and if a conflict occurs, return the conflict clause
         * 
         * @return Clause* Conflict clause or nullptr if no conflicts occured
         */
        Clause* processPropagationQueue();

        /**
         * @brief Attempts to move the watched literals of a clause when the variable at index goes false in the clause, and sets the remaining variable if this doesn't happen
         * 
         * @param clause Clause to attempt propagation for
         * @param index Index of the variable that has gone false in the clause
         * @return true if no conflicts occur
         * @return false otherwise
         */
        bool unitPropagate(Clause& clause, unsigned int index);
        
        /**
         * @brief Unused in the CDCL implementation as it is exceedingly slow, even for preprocessing as it is O(numVariables * numClauses)
         * 
         * @return true 
         * @return false 
         */
        bool pureLiteral();
        
        /**
         * @brief Assigns a random variable with the VSIDS heuristic
         * 
         * @return true if there was an unassigned variable we could assign
         * @return false if all variables were already assigned
         */
        bool decide();
       
        /**
         * @brief Analyses the conflict to find the UIP and generate a learnt clause
         * 
         * @details
         * Amazing O(n) algorithm described in the MiniSAT solver is used to find this, as this traversal is by far the fastest. 
         * http://minisat.se/downloads/MiniSat.pdf Fig. 10 
         * 
         * @param conflictingClause The clause that caused the conflict
         * @param outClauseSet Pointer to preallocated set to populate with literals for the learnt clause
         * @param outUniqueImplicationPoint The unique implication point which must be immediately assigned
         * @return unsigned int The decision level to backtrack too
         */
        unsigned int analyseConflict(Clause& conflictingClause, std::set<int>* outClauseSet, int* outUniqueImplicationPoint);

        /**
         * @brief Non chronologically backjump to a previous level as obtained with analyseConflict
         * 
         * @param clause Conflicting clause
         * @return true if a backjump was done succesfully
         * @return false if we were at decision level 0, meaning the problem is unsatisfiable
         */
        bool backjump(Clause& clause);

        /**
         * @brief Add a given clause, usually a learned backjump clause (lemma) to the clause set
         * 
         * @param clause Clause* to add to the set
         */
        void learn(Clause* clause);

        /**
         * @brief Backjumps to decision level 0, leaving only level 0 propagations/learnt literals assigned
         * 
         */
        void restart();

        /**
         * @brief Calculates a given index of the Luby sequence
         * 
         * @details
         * The luby sequence is
         *  - 2^{k-1} if i = 2^k - 1
         *  - luby(i-2^{k-1}+1) otherwise
         * 
         * @param i Index of the luby sequence to calculate
         * @return unsigned int Luby sequence at the given index
         */
        unsigned int luby(unsigned int i);
    };
}

#endif