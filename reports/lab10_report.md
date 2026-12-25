---
title: "Evolutionary Computation (Lab 10: Own method)"
author:
  - "Oliwier Necelman 160300"
  - "Karol Okoń 160323"
geometry: margin=2.2cm
monofont: DejaVu Sans Mono
header-includes:
  - \usepackage{float}
  - \floatplacement{figure}{H}
  - \usepackage{booktabs}
---

# Problem description

Given $n$ nodes, each with coordinates and a cost, select exactly
$m = \lceil n/2 \rceil$ nodes and form a Hamiltonian cycle through them. The
objective is to minimize the cycle length plus the costs of the selected nodes:

$$
f(C) = \sum_{i=1}^{m} d\left(C_i, C_{(i \bmod m) + 1}\right)
       + \sum_{i=1}^{m} c(C_i),
$$

where $d$ is the distance between two nodes and $c$ is the node cost. Distances
are Euclidean distances rounded mathematically to integers. Both instances
contain $n=200$ nodes, so each solution selects $m=100$.

# Starting point and the global optimum

So far the two best methods were the iterated local search (ILS, lab 6) and
the hybrid evolutionary algorithm with operator 1 (HEA, lab 9). HEA had the
best average on instance A (71\,525) and ILS the best average on instance B
(48\,278). That is why in this report I compare my method with these two
methods only.

Before the experiments I checked how far the best results from the previous
labs are from the global optimum. I computed the exact optimum of both
instances with integer linear programming: a binary variable for every edge
and every node, degree constraints (a selected node has two cycle edges, an
unselected one none), exactly 100 selected nodes, and subtour elimination
constraints added iteratively, first on the LP relaxation and then on the
integer solutions, until the solution was a single cycle (MILP solver HiGHS,
optimality gap 0). The optimal values are:

- **instance A: 71\,484** (proven in about 8 minutes),
- **instance B: 48\,149** (proven in about 18 minutes).

These are exactly the best results we already found in the previous labs (on
A by ILS and HEA, on B by ILS). So the best result cannot be improved any
more by any method, we have already reached it. The only things I could still
improve are the average and the maximum (the worst run), and how often a
method gets to the global optimum. This is what I focused on.

# Own method: HEA with random-moves perturbation

My method is the HEA from lab 9 in which most offspring are not created by
recombination, but by a perturbation of one parent, like in ILS. So it is a
mix of the two best methods so far: an elite population (from HEA) in which
every new solution is either a recombination of two parents (operator 1 from
lab 9) or a perturbed copy of one parent improved by local search (from ILS).

```
procedure OWN(timeLimit):
    X <- empty population
    while |X| < 20:
        x <- LocalSearch(random solution)
        if f(x) differs from f(y) for every y in X:     ▷ no copies
            add x to X
    repeat
        draw two different parents a, b from X with the uniform probability
        with probability 0.2:
            y <- Recombine-1(a, b)                      ▷ operator 1 from lab 9
        otherwise:
            y <- RandomMoves(copy of a, k = 5)          ▷ perturbation from ILS
        y <- LocalSearch(y)
        w <- the worst solution in X
        if f(y) < f(w) and f(y) differs from f(x) for every x in X:
            X <- X \ {w} ∪ {y}
    until elapsed time ≥ timeLimit
    return the best solution in X

procedure RandomMoves(y, k):
    repeat k times, each move with probability 1/2:
        reverse a random part of y                      ▷ two-edges exchange
        or replace a random selected node with a random unselected node
    return y

procedure Recombine-1(a, b):                            ▷ copied from lab 9
    N <- nodes(a) ∩ nodes(b)                            ▷ common nodes
    E <- edges(a) ∩ edges(b)                            ▷ common undirected edges
    P <- connected components of the graph (N, E), each ordered as a path
    while |nodes in P| < m:
        v <- random node not in P
        add the single-node subpath [v] to P
    shuffle P
    reverse every subpath of P with probability 1/2
    return the concatenation of the subpaths of P
```

- **Population, selection and replacement** are the same as in HEA (lab 9):
  20 different local optima from random starting solutions, two different
  parents drawn uniformly, steady state with elite selection (the offspring
  replaces the worst solution if it is better and is not a copy, a copy being
  a solution with the same objective value).
- **Operators**: in 20% of the iterations operator 1 from lab 9 (all common
  nodes and edges of both parents, the rest random, subpaths joined in a
  random order). In 80% of the iterations the random-moves perturbation of
  ILS (lab 6) with $k=5$ moves, applied to a copy of parent $a$.
- **Local search** after every operator: the steepest local search with the
  list of moves from lab 5 (`ListOfMovesSolver`), the same as in ILS and HEA.
- **Stopping condition**: 2500 ms, including the initial population.

The idea is that the perturbation keeps the population improving with small
steps around good solutions (this is what made ILS strong), while the
population keeps several different good solutions at the same time, so a run
does not depend on one current solution like in ILS. A perturbation of only 5
moves also makes local search much faster than after the strongly randomized
operator 1, so the algorithm does almost twice as many iterations as HEA.

I experimented with several variants before I chose this one: accepting an
offspring worse than the worst solution with a small probability (it
replaced a random solution other than the best one), drawing one of the two
recombination operators from lab 9 in every iteration, a population of 10
instead of 20, restarting half of the population after a longer stagnation,
and the candidate-move local search from lab 4 instead of the list of moves.
None of them was better on both instances, so I kept the simplest version.
At the end I tuned its two parameters, the perturbation strength $k$ and
the share of recombination ($k=3$ and 40% recombination were clearly worse
already in the first tests). To avoid fitting the parameters to the seeds of
the experiment, I compared $k \in \{4, 5, 6\}$ and 0, 10 and 20%
recombination on different seeds (100--119) and chose $k=5$ with 20%
recombination; it was the best one on instance B and as good as the others
on instance A.

# Computational experiment

The parameters are the same as in labs 7 and 9: 20 runs per instance (seeds
0--19) with a time limit of 2500 ms per run, every run started from a random
solution. The parameters of my method were chosen on different seeds
(100--119), so the final results below are not fitted to the seeds of the
experiment. ILS (random moves, $k = 16$) and HEA with operator 1 are the results
from lab 9, obtained on the same computer with the same time limit. Lower
objective values are better; the tables show the average and the
minimum--maximum range over the 20 runs.

\begin{table}[H]
\centering
\small
\textbf{Objective function}\\[6pt]
\begin{tabular}{l r@{\ (}r@{ -- }r@{)\hspace{1.5em}} r@{\ (}r@{ -- }r@{)}}
\toprule
Method & \multicolumn{3}{c}{Instance A} & \multicolumn{3}{c}{Instance B} \\
\cmidrule(lr){2-4} \cmidrule(l){5-7}
& \multicolumn{3}{c}{av (min -- max)} & \multicolumn{3}{c}{av (min -- max)} \\
\midrule
Iterative Local Search                     & 71\,575 & 71\,484 & 71\,960 & 48\,278 & 48\,149 & 48\,689 \\
Hybrid evolutionary algorithm, operator 1  & 71\,525 & 71\,484 & 71\,705 & 48\,365 & 48\,165 & 48\,622 \\
Own method                                 & \textbf{71\,512} & 71\,484 & \textbf{71\,689} & \textbf{48\,216} & 48\,149 & \textbf{48\,422} \\
\midrule
Global optimum                             & \multicolumn{3}{c}{71\,484} & \multicolumn{3}{c}{48\,149} \\
\bottomrule
\end{tabular}
\end{table}

\begin{table}[H]
\centering
\small
\textbf{Runs that reached the global optimum}\\[6pt]
\begin{tabular}{l c c}
\toprule
Method & Instance A & Instance B \\
\midrule
Iterative Local Search                     & 10/20 & 1/20 \\
Hybrid evolutionary algorithm, operator 1  & 6/20  & 0/20 \\
Own method                                 & \textbf{15/20} & \textbf{2/20} \\
\bottomrule
\end{tabular}
\end{table}

\begin{table}[H]
\centering
\small
\textbf{Running time [ms]}\\[6pt]
\begin{tabular}{l r@{\ (}r@{ -- }r@{)\hspace{1.5em}} r@{\ (}r@{ -- }r@{)}}
\toprule
Method & \multicolumn{3}{c}{Instance A} & \multicolumn{3}{c}{Instance B} \\
\cmidrule(lr){2-4} \cmidrule(l){5-7}
& \multicolumn{3}{c}{av (min -- max)} & \multicolumn{3}{c}{av (min -- max)} \\
\midrule
Iterative Local Search                     & 2500.394 & 2500.024 & 2500.984 & 2500.453 & 2500.085 & 2500.990 \\
Hybrid evolutionary algorithm, operator 1  & 2500.281 & 2500.147 & 2500.506 & 2500.273 & 2500.158 & 2500.464 \\
Own method                                 & 2500.172 & 2500.090 & 2500.419 & 2500.161 & 2500.091 & 2500.265 \\
\bottomrule
\end{tabular}
\end{table}

\begin{table}[H]
\centering
\small
\textbf{Iterations of the main loop}\\[6pt]
\begin{tabular}{l r@{\ (}r@{ -- }r@{)\hspace{1.5em}} r@{\ (}r@{ -- }r@{)}}
\toprule
Method & \multicolumn{3}{c}{Instance A} & \multicolumn{3}{c}{Instance B} \\
\cmidrule(lr){2-4} \cmidrule(l){5-7}
& \multicolumn{3}{c}{av (min -- max)} & \multicolumn{3}{c}{av (min -- max)} \\
\midrule
Iterative Local Search                     & 3\,379 & 3\,312 & 3\,443 & 3\,394 & 3\,311 & 3\,474 \\
Hybrid evolutionary algorithm, operator 1  & 7\,700 & 6\,331 & 9\,211 & 7\,453 & 6\,289 & 8\,745 \\
Own method                                 & 14\,149 & 9\,085 & 15\,555 & 14\,393 & 11\,424 & 16\,015 \\
\bottomrule
\end{tabular}
\end{table}

\begin{table}[H]
\centering
\small
\textbf{Population statistics (HEA and own method)}\\[6pt]
\begin{tabular}{l l r@{\ (}r@{ -- }r@{)\hspace{1.5em}} r@{\ (}r@{ -- }r@{)}}
\toprule
Statistic & Method & \multicolumn{3}{c}{Instance A} & \multicolumn{3}{c}{Instance B} \\
\cmidrule(lr){3-5} \cmidrule(l){6-8}
& & \multicolumn{3}{c}{av (min -- max)} & \multicolumn{3}{c}{av (min -- max)} \\
\midrule
Offspring rejected as copies & HEA & 3\,749 & 2\,557 & 6\,088 & 3\,621 & 2\,241 & 5\,526 \\
                             & Own & 11\,496 & 7\,174 & 12\,736 & 11\,630 & 9\,085 & 13\,049 \\
Offspring added              & HEA & 262 & 225 & 304 & 273 & 219 & 325 \\
                             & Own & 305 & 263 & 364 & 346 & 261 & 406 \\
Final: common nodes          & HEA & 99 & 98 & 99 & 98 & 98 & 99 \\
                             & Own & 99 & 98 & 99 & 98 & 98 & 99 \\
Final: common edges          & HEA & 93 & 92 & 94 & 93 & 92 & 95 \\
                             & Own & 92 & 89 & 94 & 94 & 90 & 95 \\
\bottomrule
\end{tabular}
\end{table}

For ILS one iteration is one perturbation with local search, for HEA and my
method one offspring (with local search). The common nodes and edges are the
averages over all 190 pairs of solutions in the final population.

## Results

My method has the best average and the best worst run on both instances:
71\,512 on A (HEA 71\,525, ILS 71\,575) and 48\,216 on B (ILS 48\,278, HEA
48\,365). The improvement of the maximum is especially visible on B: 48\,422
compared with 48\,622 for HEA and 48\,689 for ILS (on A 71\,689 vs 71\,705
and 71\,960). The best result is the
global optimum on both instances, the same as before; as explained above,
this one cannot be better.

The main advantage of my method is **how often it reaches the global
optimum**: 15 of 20 runs on instance A (ILS 10, HEA 6) and 2 of 20 on
instance B (ILS 1, HEA 0). The figure below shows every run as one bar: the
height is the distance from the optimum and a dot means that the run reached
it. On A only 5 runs of my method did not reach the optimum and 2 of them are
at most 40 above it. On B the optimum is much harder to reach in 2.5 s for
all methods; there is a very good solution 48\,150, only 1 above the optimum
but with 5 different nodes, and the runs often end in it (5 runs of my method
and 3 of ILS). On B 15 of my 20 runs are at most 40 above the optimum (ILS 8,
HEA 2), and no run is as bad as the worst runs of ILS and HEA.

![Distance from the global optimum of every run, sorted. Dots mark runs that reached the optimum; small numbers show distances too small to see as a bar.](figures/lab10_runs.png){width=100%}

ILS on instance B varies between experiments: when I ran it again on the
same computer for the time curves below, it got 48\,250 on B instead of
48\,278. My method is better also than this result (48\,216).

## Convergence in time

The curves below were recorded in separate runs of the same three
configurations (20 seeds per instance, one run at a time, like in the main
experiment) with a version of the programs that only additionally logs the
best objective and the population every 10 ms. My method and HEA got
practically the same final results as in the tables (my method 71\,511 and
48\,218), ILS 71\,569 on A and 48\,250 on B. The curves show the average over 20 runs of the best
solution found so far; a curve starts when all 20 runs have a solution (for
HEA and my method after the initial population).

![Average best solution found so far as a function of time.](figures/lab10_convergence.png){width=100%}

ILS improves fastest at the beginning, because it starts working on one
solution immediately. HEA with operator 1 converges after about 0.5 s and
later almost does not improve. My method is slower at the beginning,
because 80% of the offspring are only small changes of one solution, but it
keeps improving until the end of the run. On B it gets below HEA after about
0.9 s and below ILS after about 1.2 s, on A below HEA after about 1.5 s; on
both instances it ends with the best average, and its curve is still going
down when the time limit stops it.

![Average number of common edges of a pair of solutions in the population as a function of time (HEA and own method).](figures/lab10_population.png){width=100%}

The second figure explains why. In HEA with operator 1 the population
converges very quickly: after about 0.4 s on A (0.55 s on B) a pair of
solutions has 92 common edges out of 100 and this does not change any more,
so the algorithm only searches around one region. In my method the
population converges more slowly (about 0.8 s on A and 1.2 s on B), so it
keeps different good solutions for longer. At the end both populations are
converged in the same way (92--93 common edges), but my method gets there
later and with better solutions. Many copies (81% of the offspring) are the
price for this: after a small perturbation local search very often returns
to the same local optimum, like in ILS. These iterations are cheap, so it is
not a big problem.

# Visualization of the best solutions

The best solutions of my method are the global optima of both instances.
Node color encodes the node cost (darker means more expensive). Selected nodes
are drawn larger, the solid line shows the cycle, and the dotted line marks
the edge from the last node back to the first.

![Best solutions of the own method (global optima).](figures/lab10_best_solutions.png){width=100%}

# Best solutions

Node numbers are 0-based, as in the data and source code. Both solutions were
checked: each contains 100 different node numbers from 0--199, and the
objective computed from the instance data (cycle length plus node costs) is
equal to the reported value.

**Instance A, own method** (objective 71\,484, the global optimum)

```
150 106 113  89  42 151 182  57  64 107  88  78 193 153 170 146 159 130  47 147
101  29 178 184 136 186 164   1 169   3  50  93  85 174   8  54   9  33 131  36
177  52 179  53 140 144  67  16  51 156  35 185 102  28 180 132  76   4  71 157
 91  80  48  31  60 116 149  63 168  49 108 152 100 123  83 160  97 127  69 129
104 171   2 189 187  30 141  87  45  73 135 114 181 192 158  58  84 134  72 176
```

**Instance B, own method** (objective 48\,149, the global optimum)

```
153  14   2  20  74  17 171  99  88 179  87  82  51  85  59  73 167 181 152  34
 24  67  66  27 151   3 184  46  72 117   8 120 133 136 172 160  69 183  30  21
 38  47 140 154  26 125 177 170 115 155  71  40  60 157  45 134 175  36 197   6
 29 132 103 178  65 145  28 149  13 146  37 116 147  42 121 198  96  48  89  57
185  76 162 192  54 187  70 190  81  94 105  61 196 114  10  90 129 127  80 182
```

# Conclusions

- **The best results from the previous labs are the global optima**
  (71\,484 and 48\,149, proven with integer linear programming), so the best
  result cannot be improved; only the average, the worst run and the number
  of runs at the optimum can.
- **My method has the best average and the best worst run on both
  instances** (71\,512 and 48\,216; worst 71\,689 and 48\,422) among all
  methods so far, also compared with a second run of ILS on B (48\,250).
- **It reaches the global optimum most often**: 15/20 runs on A (ILS 10,
  HEA 6) and 2/20 on B (ILS 1, HEA 0).
- **Perturbation instead of most recombinations helps the population.** Small
  random moves with local search are cheap (almost twice as many
  iterations as HEA) and the population converges more slowly than in HEA,
  so the algorithm keeps improving during the whole run.

# Source code and data

The method is implemented in
`src/lab10_algos/my1/HybridEvolutionarySolverModified.cpp` (algorithm name
`HEAOwn` in `src/TestAlgo.cpp`). It uses the random-moves perturbation from
`src/lab6_algos/ILS.cpp`, operator 1 from
`src/lab9_algos/CommonSubpathsRecombinator.cpp` and the local search
`src/lab5_algos/ListOfMovesSolver.cpp`.

The experiment is defined in `tests/lab10_test.py` and run with
`python3 scripts/run_experiment.py --source tests/lab10_test.py`; raw results
are in `results/lab10_results.json` (ILS and HEA in `results/lab9_results.json`).
The global optima were computed with `python3 scripts/lab10/exact_optimum.py
data/InstanceA.csv` (and the same for instance B).

\vspace{2em}
\noindent{\footnotesize\textit{Today presenting in exile in a better group.}}
