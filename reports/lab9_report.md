---
title: "Evolutionary Computation (Lab 9: Hybrid Evolutionary Algorithm)"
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

# Hybrid evolutionary algorithm (HEA)

The hybrid evolutionary algorithm combines recombination of good solutions with
local search: every solution in the population is a local optimum. It is a
steady state algorithm with elite selection, as in the lecture: there are no
generations, a new offspring is constructed in every iteration and it can enter
the population immediately, replacing the worst solution.

```
procedure HEA(timeLimit):
    X <- empty population
    while |X| < 20:
        x <- LocalSearch(random solution)
        if f(x) differs from f(y) for every y in X:     ▷ no copies
            add x to X
    repeat
        draw two different parents a, b from X with the uniform probability
        y <- Recombine(a, b)
        if local search after recombination is enabled:
            y <- LocalSearch(y)
        w <- the worst solution in X
        if f(y) < f(w) and f(y) differs from f(x) for every x in X:
            X <- X \ {w} ∪ {y}
    until elapsed time ≥ timeLimit
    return the best solution in X
```

- **Population**: 20 solutions (elite population). The initial population is
  made of random solutions improved by local search. Copies are not allowed;
  following the assignment and the lecture, two solutions are treated as copies
  when they have the same value of the objective function. A copy in the
  initial population is discarded and another random solution is generated.
- **Selection**: the two parents are two *different* members of the
  population, both drawn with the uniform probability.
- **Replacement**: the offspring replaces the worst solution if it is better
  than it and it is not a copy of any solution in the population (otherwise the
  offspring is discarded). Hence the best solution is never lost.
- **Local search**: the steepest local search with the list of moves from
  lab 5 (`ListOfMovesSolver`; inter-route exchange of a selected and an
  unselected node and intra-route two-edges exchange). It is the same local
  search as in MSLS, ILS and LNS.
- **Stopping condition**: the same time limit as for ILS and LNS, 2500 ms,
  including the construction of the initial population.

## Operator 1: common subpaths with random completion

The offspring contains all nodes and edges common to both parents. The common
edges (an edge is common if both parents contain it, in either direction)
link the common nodes into common subpaths; a common node without a common
edge is a single-node subpath. Then random nodes not chosen yet are added as
single-node subpaths until the offspring has $m=100$ nodes. Finally the
subpaths are put in a random order and each of them is reversed with
probability 1/2, which is the random choice of the end through which the
subpath is connected to the previous one.

```
procedure RECOMBINE-1(a, b):
    N <- nodes(a) ∩ nodes(b)                       ▷ common nodes
    E <- edges(a) ∩ edges(b)                       ▷ common undirected edges
    P <- connected components of the graph (N, E), each ordered as a path
    while |nodes in P| < m:
        v <- random node not in P
        add the single-node subpath [v] to P
    shuffle P
    reverse every subpath of P with probability 1/2
    return the concatenation of the subpaths of P
```

The operator is strongly randomized: everything except the common subpaths is
random, so the offspring is usually much worse than the parents before local
search. All common nodes and common edges are preserved.

## Operator 2: one parent restricted to common nodes, repaired

One parent (the first drawn parent $a$, i.e. a parent chosen at random) is the
starting solution. All its nodes that are not present in the other parent $b$
are removed, which leaves exactly the common nodes in the order and traversal
direction of $a$. The solution is then repaired in the same way as in LNS
(lab 7), with the weighted 2-regret greedy cycle ($\alpha = 0.5$): it inserts
unselected nodes into the incomplete cycle until it has $m=100$ nodes.

```
procedure RECOMBINE-2(a, b):
    y <- a without the nodes that are not in b    ▷ order and direction of a
    while |y| < m:
        for every unselected node v:
            D1(v), D2(v) <- the two smallest insertion costs of v into an edge
                            (u, w) of y: d(u,v) + d(v,w) - d(u,w) + c(v)
        v* <- argmax over v of  alpha * (D2(v) - D1(v)) - (1 - alpha) * D1(v)
        insert v* into its cheapest edge of y
    return y
```

The common subpaths of the parents stay together after the removal. The
repair heuristic, like in LNS, may insert a new node into any edge, so
occasionally it splits a common edge (in a check on 200 pairs of random local
optima this happened about once per offspring). All common nodes, their order
and direction from parent $a$ are preserved.

Operator 2 is tested in two versions: with local search after recombination
and without it. In the second version local search is still used for the
initial population.

# Computational experiment

The experiment parameters are the same as for ILS and LNS in lab 7: each method
was run 20 times per instance (seeds 0--19) with a time limit of 2500 ms per
run, which is the average running time of MSLS on the computer used. To compare
all methods on the same machine, MSLS (400 local search runs), ILS (16 random
moves perturbation) and the best LNS configuration from lab 7 (five random
chains destroyer, local search postprocessor) were rerun together with HEA.
Lower objective values are better; the tables show the average and the
minimum--maximum range over the 20 runs.

\begin{table}[H] 
\centering 
\small 
\textbf{Objective function}\\[6pt] 
\resizebox{\textwidth}{!}{\begin{tabular}{l r@{\ (}r@{ -- }r@{)\hspace{1.5em}} r@{\ (}r@{ -- }r@{)}} 
\toprule 
Method & \multicolumn{3}{c}{Instance A} & \multicolumn{3}{c}{Instance B} \\ 
\cmidrule(lr){2-4} \cmidrule(l){5-7} 
& \multicolumn{3}{c}{av (min -- max)} & \multicolumn{3}{c}{av (min -- max)} \\ 
\midrule
Multiple starts Local Search                                                      & 73\,660 & 73\,187 & 74\,256 & 50\,206 & 49\,675 & 50\,458 \\
Iterative Local Search                                                            & 71\,575 & 71\,484 & 71\,960 & 48\,278 & 48\,149 & 48\,689 \\
Large Neighborhood Search, 5 random chains destroyer, local search postprocessor  & 71\,726 & 71\,679 & 71\,843 & 48\,716 & 48\,215 & 49\,362 \\
Hybrid evolutionary algorithm, operator 1, local search                           & 71\,525 & 71\,484 & 71\,705 & 48\,365 & 48\,165 & 48\,622 \\
Hybrid evolutionary algorithm, operator 2, local search                           & 72\,706 & 72\,098 & 73\,423 & 48\,937 & 48\,348 & 49\,419 \\
Hybrid evolutionary algorithm, operator 2, no local search                        & 72\,868 & 72\,281 & 73\,603 & 49\,287 & 48\,666 & 50\,289 \\
\bottomrule 
\end{tabular}} 
\end{table} 

\begin{table}[H] 
\centering 
\small 
\textbf{Running time [ms]}\\[6pt] 
\resizebox{\textwidth}{!}{\begin{tabular}{l r@{\ (}r@{ -- }r@{)\hspace{1.5em}} r@{\ (}r@{ -- }r@{)}} 
\toprule 
Method & \multicolumn{3}{c}{Instance A} & \multicolumn{3}{c}{Instance B} \\ 
\cmidrule(lr){2-4} \cmidrule(l){5-7} 
& \multicolumn{3}{c}{av (min -- max)} & \multicolumn{3}{c}{av (min -- max)} \\ 
\midrule
Multiple starts Local Search                                                      & 2554.579 & 2520.003 & 2588.011 & 2473.374 & 2452.008 & 2528.421 \\
Iterative Local Search                                                            & 2500.394 & 2500.024 & 2500.984 & 2500.453 & 2500.085 & 2500.990 \\
Large Neighborhood Search, 5 random chains destroyer, local search postprocessor  & 2500.618 & 2500.007 & 2501.261 & 2500.753 & 2500.002 & 2501.257 \\
Hybrid evolutionary algorithm, operator 1, local search                           & 2500.281 & 2500.147 & 2500.506 & 2500.273 & 2500.158 & 2500.464 \\
Hybrid evolutionary algorithm, operator 2, local search                           & 2500.338 & 2500.166 & 2500.537 & 2500.307 & 2500.147 & 2500.596 \\
Hybrid evolutionary algorithm, operator 2, no local search                        & 2500.296 & 2500.160 & 2500.504 & 2500.329 & 2500.138 & 2500.766 \\
\bottomrule 
\end{tabular}} 
\end{table} 

\begin{table}[H] 
\centering 
\small 
\textbf{Iterations of the main loop}\\[6pt] 
\resizebox{\textwidth}{!}{\begin{tabular}{l r@{\ (}r@{ -- }r@{)\hspace{1.5em}} r@{\ (}r@{ -- }r@{)}} 
\toprule 
Method & \multicolumn{3}{c}{Instance A} & \multicolumn{3}{c}{Instance B} \\ 
\cmidrule(lr){2-4} \cmidrule(l){5-7} 
& \multicolumn{3}{c}{av (min -- max)} & \multicolumn{3}{c}{av (min -- max)} \\ 
\midrule
Iterative Local Search                                                            & 3\,379 & 3\,312 & 3\,443 & 3\,394 & 3\,311 & 3\,474 \\
Large Neighborhood Search, 5 random chains destroyer, local search postprocessor  & 2\,002 & 1\,937 & 2\,074 & 1\,989 & 1\,780 & 2\,108 \\
Hybrid evolutionary algorithm, operator 1, local search                           & 7\,700 & 6\,331 & 9\,211 & 7\,453 & 6\,289 & 8\,745 \\
Hybrid evolutionary algorithm, operator 2, local search                           & 8\,800 & 6\,512 & 14\,858 & 9\,108 & 5\,309 & 16\,919 \\
Hybrid evolutionary algorithm, operator 2, no local search                        & 13\,824 & 8\,333 & 38\,868 & 12\,845 & 6\,100 & 21\,642 \\
\bottomrule 
\end{tabular}} 
\end{table} 

\begin{table}[H] 
\centering 
\small 
\textbf{HEA: offspring rejected as copies}\\[6pt] 
\begin{tabular}{l r@{\ (}r@{ -- }r@{)\hspace{1.5em}} r@{\ (}r@{ -- }r@{)}} 
\toprule 
Method & \multicolumn{3}{c}{Instance A} & \multicolumn{3}{c}{Instance B} \\ 
\cmidrule(lr){2-4} \cmidrule(l){5-7} 
& \multicolumn{3}{c}{av (min -- max)} & \multicolumn{3}{c}{av (min -- max)} \\ 
\midrule
Hybrid evolutionary algorithm, operator 1, local search                           & 3\,749 & 2\,557 & 6\,088 & 3\,621 & 2\,241 & 5\,526 \\
Hybrid evolutionary algorithm, operator 2, local search                           & 8\,395 & 5\,455 & 14\,810 & 7\,946 & 3\,557 & 14\,979 \\
Hybrid evolutionary algorithm, operator 2, no local search                        & 13\,414 & 8\,215 & 38\,787 & 11\,211 & 4\,754 & 21\,578 \\
\bottomrule 
\end{tabular} 
\end{table} 

\begin{table}[H] 
\centering 
\small 
\textbf{HEA: offspring added to the population}\\[6pt] 
\begin{tabular}{l r@{\ (}r@{ -- }r@{)\hspace{1.5em}} r@{\ (}r@{ -- }r@{)}} 
\toprule 
Method & \multicolumn{3}{c}{Instance A} & \multicolumn{3}{c}{Instance B} \\ 
\cmidrule(lr){2-4} \cmidrule(l){5-7} 
& \multicolumn{3}{c}{av (min -- max)} & \multicolumn{3}{c}{av (min -- max)} \\ 
\midrule
Hybrid evolutionary algorithm, operator 1, local search                           & 262 & 225 & 304 & 273 & 219 & 325 \\
Hybrid evolutionary algorithm, operator 2, local search                           & 47 & 36 & 56 & 61 & 46 & 83 \\
Hybrid evolutionary algorithm, operator 2, no local search                        & 46 & 32 & 54 & 56 & 39 & 74 \\
\bottomrule 
\end{tabular} 
\end{table} 

\begin{table}[H] 
\centering 
\small 
\textbf{HEA: average common nodes in the final population}\\[6pt] 
\begin{tabular}{l r@{\ (}r@{ -- }r@{)\hspace{1.5em}} r@{\ (}r@{ -- }r@{)}} 
\toprule 
Method & \multicolumn{3}{c}{Instance A} & \multicolumn{3}{c}{Instance B} \\ 
\cmidrule(lr){2-4} \cmidrule(l){5-7} 
& \multicolumn{3}{c}{av (min -- max)} & \multicolumn{3}{c}{av (min -- max)} \\ 
\midrule
Hybrid evolutionary algorithm, operator 1, local search                           & 99 & 98 & 99 & 98 & 98 & 99 \\
Hybrid evolutionary algorithm, operator 2, local search                           & 95 & 93 & 98 & 95 & 91 & 98 \\
Hybrid evolutionary algorithm, operator 2, no local search                        & 95 & 93 & 98 & 94 & 90 & 97 \\
\bottomrule 
\end{tabular} 
\end{table} 

\begin{table}[H] 
\centering 
\small 
\textbf{HEA: average common edges in the final population}\\[6pt] 
\begin{tabular}{l r@{\ (}r@{ -- }r@{)\hspace{1.5em}} r@{\ (}r@{ -- }r@{)}} 
\toprule 
Method & \multicolumn{3}{c}{Instance A} & \multicolumn{3}{c}{Instance B} \\ 
\cmidrule(lr){2-4} \cmidrule(l){5-7} 
& \multicolumn{3}{c}{av (min -- max)} & \multicolumn{3}{c}{av (min -- max)} \\ 
\midrule
Hybrid evolutionary algorithm, operator 1, local search                           & 93 & 92 & 94 & 93 & 92 & 95 \\
Hybrid evolutionary algorithm, operator 2, local search                           & 76 & 67 & 92 & 84 & 71 & 94 \\
Hybrid evolutionary algorithm, operator 2, no local search                        & 75 & 64 & 93 & 80 & 68 & 93 \\
\bottomrule 
\end{tabular} 
\end{table}

The iteration counts of ILS and LNS do not include the starting solution. For HEA
one iteration is the construction of one offspring (with local search if it is
enabled); the 20 local search runs of the initial population are not counted,
but their time is included in the 2500 ms. An offspring is a copy if its
objective is equal to the objective of a solution in the population; offspring
that are not copies and are worse than the worst solution are also discarded,
so the number of copies plus the number of added offspring is lower than the
number of iterations. The last two tables measure the diversity of the final
population: the average number of common nodes (out of 100) and of common
undirected edges over all 190 pairs of its solutions.

## Comparison of the recombination operators

**Operator 1** gives the best HEA results: 71\,525 on average on instance A
and 48\,365 on instance B. About half of its offspring are copies after local
search (3\,749 of 7\,700 on A), but in every run 219--325 offspring improve
the population. At the end the population is strongly converged (99 of 100
common nodes and 93 common edges on average), but in contrast to premature
convergence it converges to very good solutions: the best solution on
instance A (71\,484) is the same as the best ILS solution.

**Operator 2** is clearly worse (72\,706 on A and 48\,937 on B with local
search), even though its final population is more diverse (95 common nodes,
76--84 common edges). The reason is that, apart from the choice of the parents,
the operator is deterministic: removing the nodes of $a$ that are not in $b$,
the greedy 2-regret repair and the steepest local search contain no random
element. For a fixed population there are only $20 \cdot 19 = 380$ ordered
pairs of parents, so at most 380 different offspring can be produced; once
none of them is better than the worst solution, the population does not change
any more. Moreover the parents share most of their nodes, so only a few nodes
are reinserted and the offspring usually reproduces one of the parents. This
is visible in the statistics: 95% of the offspring on instance A (87% on
B) are copies and only 36--83 offspring are added to the population during a
whole run, compared with 219--325 for operator 1. The algorithm stagnates
after a short time, which is a form of premature convergence caused by the
lack of randomization in the operator. As noted in the lecture, in HAE with
elite selection the diversification is usually provided by local search and
by a randomized recombination operator; operator 1 has both, operator 2 none.

**Local search after operator 2** improves the results (72\,706 vs 72\,868 on
A and 48\,937 vs 49\,287 on B). Without local search the iterations are much
faster (the repair inserts only a few nodes), so more offspring are generated
(13\,824 vs 8\,800 on A), but almost all of them (97% on A) are copies,
because the repaired offspring stays very close to parent $a$. The repaired
offspring is not a local optimum, so it can enter the population only if the
repair is better than the worst solution, which limits the progress.

## Comparison with MSLS, ILS and LNS

All HEA variants are better than MSLS (73\,660 on A and 50\,206 on B) on both
instances. HEA with operator 1 is better than the best LNS configuration
(71\,726 and 48\,716) on both instances, while HEA with operator 2 is worse
than LNS. Compared with ILS, HEA with operator 1 obtains a better average on
instance A (71\,525 vs 71\,575) with a lower spread (worst run 71\,705 vs
71\,960), and the same best solution 71\,484. On instance B ILS has a slightly
better average (48\,278 vs 48\,365) and a better best solution (48\,149 vs
48\,165), but HEA has a better worst run (48\,622 vs 48\,689). The two methods
are therefore comparable; the differences of the averages are below 0.2%.

\newpage

# Visualization of the best solutions

Each panel shows the best solution of one method from the tables. Node color
encodes the node cost (darker means more expensive). Selected nodes are drawn
larger, the solid line shows the cycle, and the dotted line marks the edge from
the last node back to the first.

![Best solutions for InstanceA](figures/lab9_plot_InstanceA.png){height=85%}

![Best solutions for InstanceB](figures/lab9_plot_InstanceB.png){height=85%}

# Best solutions

The following are the best solutions found by the three HEA variants. The best solutions of
MSLS, ILS and LNS are listed in the previous lab reports. Node numbers are 0-based, as in the
data and source code.

## Instance A

**Hybrid evolutionary algorithm, operator 1, local search** (objective 71,484)

```
174   8  54   9  33 131  36 177  52 179  53 140 144  67  16  51 156  35 185 102
 28 180 132  76   4  71 157  91  80  48  31  60 116 149  63 168  49 108 152 100
123  83 160  97 127  69 129 104 171   2 189 187  30 141  87  45  73 135 114 181
192 158  58  84 134  72 176 150 106 113  89  42 151 182  57  64 107  88  78 193
153 170 146 159 130  47 147 101  29 178 184 136 186 164   1 169   3  50  93  85
```

**Hybrid evolutionary algorithm, operator 2, local search** (objective 72,098)

```
 31  48  80  91 157  71 132  76   4 112 139  51  16  35 156 180  28 102 185  67
144 140  53 179  52 177  36 131  33   9  54   8 174  85  93  50   3 169   1 164
186 136 184 178  29 101 147  47 130 159 146 170 107 153 193  78  88  64  57 182
138 151  42  89 106 150 176  72 134  84  58 158 192 181 114 135  73  45  87 141
189   2 171 187  30 161 127  97 168 116 149  63  11  49 160 123 100 152 108  60
```

**Hybrid evolutionary algorithm, operator 2, no local search** (objective 72,281)

```
 51 139 112   4  76 132  71 157  91  80  48  31 108 152 100 123  83 160  49  60
116 149  63 168  97 127  69  92 171   2 189 187  30 141  87 180  28 102 185  45
 73 135 114 181 192 158  58  84 134  72 176 174 150 106  89  42 151 138 182  57
 64  88  78 193 153 170 146 159 107 130  93  50   3 169   1  47 147 101  29 178
184 136 186 164 142   8  54   9  33 131  36 177  52 179  53 140 144  67  35  16
```

## Instance B

**Hybrid evolutionary algorithm, operator 1, local search** (objective 48,165)

```
 99  88 179  87  82  51  85  59  73 167 181 152  34  24  67  66  27 151   3 184
 86  46  72 117   8 120 133 136 172 160  69 183  30  21  38  47 140 154  97 155
 71  40  60 157  45 134 175  36 197 132  29   6 115 170 125 177 158 145  28 149
 13 146  37 116 147  42 121 198  96  48  89  57 185  76 104 190  70 187  81  94
105  61 196 114  10  78  54 162 192  80 127 129  90 153  14   2  20  74  17 171
```

**Hybrid evolutionary algorithm, operator 2, local search** (objective 48,348)

```
  6 180 115 170 125 158 145  28 149  13 146  37 116 147  42 121 198  96  48 156
 89  57 185  76 104 190  70  81  94 105  61 196 114  10  78  54 162 192  80 127
129  90 153  14   2  20  74  17 171  99  88  87  82 179  51  85  59  73 167 181
152  34  24  67  66  27 151   3 184  46  72 117 120 133 136 172 160  69 189 183
 30  21  38  47 140 154  97 155  71  40  60 157  45 134 175  62  36 197 132  29
```

**Hybrid evolutionary algorithm, operator 2, no local search** (objective 48,666)

```
 98 167  73  59  85  51  82  87 179 181 152  34  24  67  99 171  17  74  20   2
 14 153  90 129  80 127  10 114 196  61 105  94  81 190  70 187  54 192 162  76
185  57  89 156  48  96 198 121  50 147 116  37 146  13 149  28 145 158 125 177
170 115 180   6  29 132 197  36  62 175 134  45 157  60  71 155  40  64  47 140
154  38  21  30 183 168  69 160 172 136 133   8 117 120  72  46 184   3 122 151
```

# Solution checker

The best solutions listed above were checked with the solution checker: each
contains 100 different node numbers from 0--199, and the objective value
computed from the instance data (cycle length plus node costs) is equal to the
reported one.

# Conclusions

- **HEA with operator 1 is one of the two best methods so far.** It has the
  best average on instance A (71\,525) and is second to ILS on instance B
  (48\,365 vs 48\,278), with the smallest range of results on instance A. It
  is better than MSLS and LNS on both instances.
- **The randomized operator 1 works better than operator 2.** Operator 1
  preserves all common nodes and edges and fills the rest randomly, and local
  search turns the offspring into a new local optimum, so the population keeps
  improving during the whole run (219--325 accepted offspring per run).
- **Operator 2 stagnates.** It is deterministic for a given pair of parents,
  so after a short time it produces only copies of solutions already in the
  population (87--97% of the offspring are copies, only 32--83 offspring are
  accepted per run). Its results (72\,706 and 48\,937) are worse than LNS and
  ILS. Additional diversification, e.g. a randomized repair or a mutation of
  the offspring, would be needed for this operator.
- **Local search after recombination helps operator 2.** Without it the
  algorithm performs more iterations but obtains worse results on both
  instances (72\,868 and 49\,287).
- **Elimination of copies and elite selection.** The population is never
  filled with copies, but with operator 1 its final solutions share 98--99
  nodes and about 93 edges, i.e. the population converges to one region of
  very good solutions, in agreement with the global convexity observed in
  lab 8.

# Source code and data

HEA is implemented in `src/lab9_algos/HybridEvolutionarySolver.cpp`, operator 1
in `src/lab9_algos/CommonSubpathsRecombinator.cpp` and operator 2 in
`src/lab9_algos/PreserveParentRecombinator.cpp`. Operator 2 uses the repair
heuristic `src/lab2_algos/GreedyCycle_2regret.cpp`, and the local search is
`src/lab5_algos/ListOfMovesSolver.cpp`.

The experiment is defined in `tests/lab9_test.py` and run with
`python3 scripts/run_experiment.py --source tests/lab9_test.py`. Raw results are
stored in `results/lab9_results.json`; the tables are generated with
`python3 scripts/generate_tables.py --source tests/lab9_test.py`, and the
figures and solution listings with
`python3 scripts/plot_best_solution.py --source results/lab9_results.json`.
