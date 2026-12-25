"""Exact lower bound / optimum for the selective TSP (exactly ceil(n/2) nodes) via
branch-and-cut-like loop: MILP (HiGHS) + generalized subtour elimination cuts
x(delta(S)) >= 2(y_k + y_l - 1), separated with a Gomory-Hu tree on fractional LP
solutions and by connected components on integer solutions.

Usage: python3 scripts/lab10/exact_optimum.py data/InstanceA.csv [time limit in seconds]
(needs numpy, scipy >= 1.9 and networkx; about 8 minutes for InstanceA, 18 for InstanceB)."""
import sys, math, time
import numpy as np
import networkx as nx
from scipy.optimize import milp, LinearConstraint, Bounds
from scipy.sparse import csr_matrix, lil_matrix

path = sys.argv[1]
time_limit = float(sys.argv[2]) if len(sys.argv) > 2 else 3600
pts = np.loadtxt(path, delimiter=";", dtype=int)
n = len(pts)
K = (n + 1) // 2
D = np.zeros((n, n), dtype=int)
for i in range(n):
    for j in range(n):
        D[i, j] = int(math.floor(math.hypot(*(pts[i, :2] - pts[j, :2])) + 0.5))
cost = pts[:, 2]

edges = [(i, j) for i in range(n) for j in range(i + 1, n)]
E = len(edges)
eid = {e: k for k, e in enumerate(edges)}
nv = E + n
c = np.concatenate([np.array([D[i, j] for i, j in edges], dtype=float), cost.astype(float)])

rows, cols, vals = [], [], []
r = 0
for i in range(n):
    for j in range(n):
        if i != j:
            rows.append(r); cols.append(eid[(min(i, j), max(i, j))]); vals.append(1.0)
    rows.append(r); cols.append(E + i); vals.append(-2.0)
    r += 1
for i in range(n):
    rows.append(r); cols.append(E + i); vals.append(1.0)
r += 1
A0 = csr_matrix((vals, (rows, cols)), shape=(r, nv))
lb0 = np.zeros(r); ub0 = np.zeros(r); lb0[-1] = ub0[-1] = K

cuts = []   # (S as frozenset, k, l)


def cut_matrix():
    if not cuts:
        return None
    M = lil_matrix((len(cuts), nv))
    for t, (S, k, l) in enumerate(cuts):
        for i in S:
            for j in range(n):
                if j not in S:
                    M[t, eid[(min(i, j), max(i, j))]] = 1.0
        M[t, E + k] -= 2.0
        M[t, E + l] -= 2.0
    return LinearConstraint(M.tocsr(), -2.0 * np.ones(len(cuts)), np.inf)


def solve(integer, tl):
    cons = [LinearConstraint(A0, lb0, ub0)]
    cm = cut_matrix()
    if cm is not None:
        cons.append(cm)
    integrality = np.ones(nv) if integer else np.zeros(nv)
    res = milp(c, constraints=cons, integrality=integrality, bounds=Bounds(0, 1),
               options={"time_limit": tl, "disp": False, "mip_rel_gap": 0})
    return res


def separate_fractional(x, y):
    G = nx.Graph()
    G.add_nodes_from(range(n))
    for k, (i, j) in enumerate(edges):
        if x[k] > 1e-6:
            G.add_edge(i, j, capacity=float(x[k]))
    # Gomory-Hu needs a connected graph: add tiny edges between components
    comps = list(nx.connected_components(G))
    for a, b in zip(comps, comps[1:]):
        G.add_edge(next(iter(a)), next(iter(b)), capacity=0.0)
    T = nx.gomory_hu_tree(G)
    found = []
    for u, v, w in T.edges(data="weight"):
        T2 = T.copy(); T2.remove_edge(u, v)
        S = nx.node_connected_component(T2, u)
        Sbar = set(range(n)) - S
        k = max(S, key=lambda i: y[i]); l = max(Sbar, key=lambda i: y[i])
        if w < 2 * (y[k] + y[l] - 1) - 1e-4:
            found.append((frozenset(S), k, l))
    return found


def separate_integer(x, y):
    G = nx.Graph()
    sel = [i for i in range(n) if y[i] > 0.5]
    G.add_nodes_from(sel)
    for k, (i, j) in enumerate(edges):
        if x[k] > 0.5:
            G.add_edge(i, j)
    comps = list(nx.connected_components(G))
    found = []
    if len(comps) > 1:
        for S in comps:
            for T in comps:
                if S is not T:
                    found.append((frozenset(S), next(iter(S)), next(iter(T))))
    return found, comps


start = time.time()
# phase 1: LP with fractional separation
for it in range(200):
    res = solve(False, 600)
    x, y = res.x[:E], res.x[E:]
    new = separate_fractional(x, y)
    new = [cu for cu in new if cu not in cuts]
    print(f"LP it {it}: bound {res.fun:.1f} cuts {len(cuts)} new {len(new)} t={time.time()-start:.0f}s", flush=True)
    if not new:
        break
    cuts.extend(new)

# phase 2: MILP with integer separation
for it in range(500):
    tl = max(10, time_limit - (time.time() - start))
    res = solve(True, tl)
    x, y = res.x[:E], res.x[E:]
    new, comps = separate_integer(x, y)
    bound = getattr(res, "mip_dual_bound", None)
    print(f"MILP it {it}: status {res.status} obj {res.fun:.0f} dual {bound} comps {len(comps)} "
          f"cuts {len(cuts)} t={time.time()-start:.0f}s", flush=True)
    if not new:
        if res.status == 0:
            print("OPTIMAL", round(res.fun))
        break
    cuts.extend(new)
