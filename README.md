# SortaSAT
SortaSAT is a SAT solver written in C++ developed as my submission for the 2024 COMP21111 SAT competition. It accepts CNF problems in the [DIMACS](http://logic.pdmi.ras.ru/~basolver/dimacs.html) format through the standard input and computes their satisfiability. A variety of algorithmic and computational optimisations were implemented to achieve a minimal runtime for the given test cases, this readme will outline their details and how they affected the solver's efficiency

## Why the name?
Throughout development, I explored a variety of techniques, optimisations, and heuristics to improve the solver's performance. With each optimisation I implemented I found many more that built upon it, and many papers detailing their performance enhancements. I'm happy with the solver's performance but there simply wasn't enough time to implement more optimisations. It has enough of the key optimisations; just enough to be sorta good, sorta SAT!

## Algorithms
I explored a few SAT algorithms when designing the solver, first experimenting with [WALKSAT](https://en.wikipedia.org/wiki/WalkSAT) to experiment with different representations of the problem and understand the difficulty of the test cases. After that, I decided the best implementation for problems this size would be to utilise the [DPLL](https://en.wikipedia.org/wiki/DPLL_algorithm) algorithm. 
The [paper](http://homepage.cs.uiowa.edu/~tinelli/papers/NieOT-JACM-06.pdf) on DPLL provided in the starting resources for the solver outlined a description of the algorithm with no optimisations that I implemented as `src/solvers/classical_dpll`. This was able to pass a fair number of test cases but routinely failed the 30 second timeout, especially on the harder test cases. I therefore utilised a series of optimisations in the solver `src/solvers/cdcl`.

## Optimisations
### 1-UIP Clause Learning
[Conflict Driven Clause Learning](https://en.wikipedia.org/wiki/Conflict-driven_clause_learning) is a major improvement on the DPLL algorithm that takes advantage of potential information derived from encountered conflicts by constructing learnt clauses from them, allowing for unit propagation to occur more often with useful propagations. There are a few approaches to construct the learnt clause during a conflict and I opted to implement 1-UIP learning. 

When a propagation occurs, the solver stores the clause that caused the propagation allowing for a "trail" to be followed, showing the reasons a literal was assigned. When a conflict occurs, the trails of each of the variables in the conflict clause are followed to obtain Unique Implication Points. These are literals that occur in every path from the latest decision literal to the conflict literals. There can be many UIPs, so my implementation finds the most recent one (1-UIP)

Its negation is then propagated, and all literals that share the 1-UIP as a reason are added to a learnt clause. This learnt clause can then be involved in unit propagation to further the search.

### Two Watched Literals
[Two Watched Literals](https://haz-tech.blogspot.com/2010/08/whos-watching-watch-literals.html?m=1) is a lazy data structure that greatly improved the performance of unit propagation in my solver. The technique chooses two literals in each clause to "watch". When these literals become false in the clause, we attempt to move them to another true or unassigned literal.

If we can't do this, it indicates every literal in the clause is false except for the other watched literal. This means this watched literal must be unit propagated, and so it is enqueued for propagation. With this data structure, checking for propagation is only done when a clause's literals are updated which reduces redundant checks.

### Variable State Independent Decaying Sum (VSIDS)
[VSIDS](https://en.wikipedia.org/wiki/Boolean_satisfiability_algorithm_heuristics#Variable_State_Independent_Decaying_Sum) is a simple but effective decision heuristic I used in the solver. It assigns each variable an activity, originally zero, and increases it if the variable is involved in a conflict. Activities are also decreased after each conflict to decrease the importance of earlier conflicts and prioritise more recent ones. When deciding a variable to assign, the variable with the highest activity is selected.

This was one of the most effective optimisations for large test cases, bringing the final hard test case down from a runtime of 96 minutes to just under a minute. I also explored [Learning Rate Based](https://cs.uwaterloo.ca/~ppoupart/publications/sat/learning-rate-branching-heuristic-SAT.pdf) heuristics which were effective for larger problems but ultimately had a worse average runtime.

### Geometric Restarts
A relatively simple optimisation, the solver resets to its original state while retaining learnt clauses and activity scores when an increasing interval of conflicts is reached. This prevents prolonged fruitless searches.
I first tried [Luby restarts]( https://www.cs.cmu.edu/~mheule/publications/rapid.pdf), however they were just barely slower than geometric restarts. Geometric restarts simply restart every $u*2^n$ conflicts, where $n$ is the number of restarts and $u$ is a constant to avoid restarting too frequently.

### Clause Deletion with LBD Heuristic
[Literal Block Distance](https://univ-artois.hal.science/hal-03299473/file/preprint.pdf) is a heuristic for clauses that is defined as the number of unique decision levels the literals in the learnt clause were assigned at. A low LBD (2) indicates "glue" clauses that are beneficial for the solver and these are excluded from periodic deletion. Additionally, clauses with a very high LBD are discarded immediately as they are unlikely to be propagated

### Bitwise Operation Satisfiability Checking
Given a clause and an interpretation, checking its satisfiability is of complexity $O(n)$. However, instead of individually checking each literal in the clause I attempted to speed up the process by taking advantage of architecture specific bitwise operations.
A clause is represented by two bitsets, `polarities` and `defined`. If a bit is set high in `polarities`, it is positive in the clause and negative otherwise. If a bit is set high in `defined`, it is present in the clause and absent otherwise.
If we then have an interpretation bitset `interp`, the result of `~(interp ^ polarities) & defined` will be a bitset where high bits are satisfied variables in the clause. The disjunction of this bitset can then be calculated efficiently by comparing it to zero, and the result shows if the clause is satisfied.

To reduce the number of bitwise instructions the bitsets store their data in chunks of `uint64_t`. Other datatypes were experimented with and can be tested by changing the `typedef` `bitset_container_t` in `lib/dynamic_bitset.h`.

## Details
### Building
A Makefile is included in the root directory of the solver and the solver can be built with `make`. C++17 or higher is required and the desired compiler can be set with the `CC` variable in the Makefile. The object files are output to `bin/` and the executable is located in the root directory as `./sat_solver`.

The executable can be run on a file containing a DIMACS problem with `./sat_solver < (file)`.

### Evaluation Directories
The evaluation directories `small_out, medium_out` and `hard_out` can be located in the root directory of the solver. They contain the res and log files for the test cases. The test cases were executed on the machines in Tootill 0.

### Credits
Links to the papers/articles that outlined the implementation of each technique are located in the details section of the CDCL class in `src/solvers/cdcl.h`. Additionally, the [MiniSAT paper](http://minisat.se/downloads/MiniSat.pdf) was very useful for creating the structure of the program.