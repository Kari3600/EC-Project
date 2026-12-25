#include "OwnSolver.h"

#include <algorithm>
#include <chrono>
#include <climits>
#include <numeric>

int OwnSolver::eval(const std::vector<int>& t) const {
    int s = 0;
    const int m = static_cast<int>(t.size());
    for (int i = 0; i < m; ++i) s += D[t[i] * n + t[(i + 1) % m]] + C[t[i]];
    return s;
}

void OwnSolver::localSearch(std::vector<int>& t, std::mt19937& rng, const std::vector<int>& active) {
    auto d = [&](int a, int b) { return D[a * n + b]; };
    std::fill(pos.begin(), pos.end(), -1);
    for (int i = 0; i < K; ++i) pos[t[i]] = i;

    auto at = [&](int i) { if (i < 0) i += K; else if (i >= K) i -= K; return t[i]; };
    auto reverseSeg = [&](int a, int b) {
        a = ((a % K) + K) % K;
        b = ((b % K) + K) % K;
        int len = ((b - a) % K + K) % K + 1;
        if (2 * len > K) {
            int na = (b + 1) % K, nb = (a - 1 + K) % K;
            a = na; b = nb; len = K - len;
        }
        for (int k = 0; k < len / 2; ++k) {
            int x = a + k, y = b - k; if (x >= K) x -= K; if (y < 0) y += K;
            std::swap(t[x], t[y]);
            pos[t[x]] = x;
            pos[t[y]] = y;
        }
    };

    std::vector<int> seg, rest;
    std::vector<int>& q = queue;
    q.clear();
    inQ.assign(n, 0);
    auto push = [&](int u) { if (!inQ[u]) { inQ[u] = 1; q.push_back(u); } };
    if (active.empty()) {
        std::vector<int> order = t;
        std::shuffle(order.begin(), order.end(), rng);
        for (int u : order) push(u);
    } else {
        for (int u : active) push(u);
    }
    {
        while (!q.empty()) {
            int qi = std::uniform_int_distribution<int>(0, static_cast<int>(q.size()) - 1)(rng);
            int v = q[qi]; q[qi] = q.back(); q.pop_back(); inQ[v] = 0;
            if (pos[v] < 0) continue;
            bool done = false;
            for (int c : cand[v]) {
                const int i = pos[v];
                const int vn = at(i + 1), vp = at(i - 1);
                if (pos[c] >= 0) {
                    const int j = pos[c];
                    const int cn = at(j + 1), cp = at(j - 1);
                    if (d(v, c) + d(vn, cn) - d(v, vn) - d(c, cn) < 0) {
                        reverseSeg(i + 1, j);
                        push(v); push(vn); push(c); push(cn);
                        done = true; break;
                    }
                    if (d(v, c) + d(vp, cp) - d(vp, v) - d(cp, c) < 0) {
                        reverseSeg(i, j - 1);
                        push(v); push(vp); push(c); push(cp);
                        done = true; break;
                    }
                    // or-opt: move a segment starting at v next to c (edge v-c created)
                    for (int dir = -1; dir <= 1 && !done; dir += 2) {
                        for (int L = 1; L <= p.maxSegment && L + 2 < K && !done; ++L) {
                            int off = (j - i) * dir; if (off < 0) off += K;
                            if (off < L) continue;   // c inside the segment
                            const int e = at(i + (L - 1) * dir);
                            const int a = at(i - dir), b = at(i + L * dir);
                            const int removeGain = d(a, b) - d(a, v) - d(e, b);
                            for (int side = 0; side < 2; ++side) {
                                const int y = side == 0 ? cn : cp;
                                int offy = (pos[y] - i) * dir; if (offy < 0) offy += K;
                                if (offy < L) continue;
                                if ((c == a && y == b) || (c == b && y == a)) continue;
                                const int delta = removeGain - d(c, y) + d(c, v) + d(e, y);
                                if (delta < 0) {
                                    seg.clear();
                                    for (int k = 0; k < L; ++k) seg.push_back(at(i + k * dir));
                                    rest.clear();
                                    for (int k = 0; k < K; ++k) {
                                        int u = t[k];
                                        int o = (k - i) * dir; if (o < 0) o += K;
                                        if (o >= L) rest.push_back(u);
                                    }
                                    const int m = static_cast<int>(rest.size());
                                    int kc = static_cast<int>(std::find(rest.begin(), rest.end(), c) - rest.begin());
                                    t.clear();
                                    if (rest[(kc + 1) % m] == y) {
                                        // c, v..e, y
                                        for (int k = 0; k <= kc; ++k) t.push_back(rest[k]);
                                        for (int k = 0; k < L; ++k) t.push_back(seg[k]);
                                        for (int k = kc + 1; k < m; ++k) t.push_back(rest[k]);
                                    } else {
                                        // y, e..v, c
                                        for (int k = 0; k < kc; ++k) t.push_back(rest[k]);
                                        for (int k = L - 1; k >= 0; --k) t.push_back(seg[k]);
                                        for (int k = kc; k < m; ++k) t.push_back(rest[k]);
                                    }
                                    for (int k = 0; k < K; ++k) pos[t[k]] = k;
                                    push(a); push(b); push(v); push(e); push(c); push(y);
                                    done = true;
                                    break;
                                }
                            }
                        }
                    }
                    if (done) break;
                } else {
                    const int vnn = at(i + 2), vpp = at(i - 2);
                    if (C[c] - C[vn] + d(v, c) + d(c, vnn) - d(v, vn) - d(vn, vnn) < 0) {
                        int k = (i + 1) % K;
                        pos[vn] = -1; t[k] = c; pos[c] = k;
                        push(v); push(c); push(vnn);
                        done = true; break;
                    }
                    if (C[c] - C[vp] + d(vpp, c) + d(c, v) - d(vpp, vp) - d(vp, v) < 0) {
                        int k = (i - 1 + K) % K;
                        pos[vp] = -1; t[k] = c; pos[c] = k;
                        push(v); push(c); push(vpp);
                        done = true; break;
                    }
                }
            }
            (void)done;
        }
    }
}

void OwnSolver::repair(std::vector<int>& t, std::mt19937& rng) {
    std::vector<char> inT(n, 0);
    for (int v : t) inT[v] = 1;
    if (t.empty()) {
        int v = std::uniform_int_distribution<int>(0, n - 1)(rng);
        t.push_back(v); inT[v] = 1;
    }
    while (static_cast<int>(t.size()) < K) {
        const int m = static_cast<int>(t.size());
        double bestScore = -1e18;
        int bestU = -1, bestPos = 0;
        for (int u = 0; u < n; ++u) {
            if (inT[u]) continue;
            int b1 = INT_MAX, b2 = INT_MAX, bp = 0;
            const int* du = &D[u * n];
            for (int k = 0; k < m; ++k) {
                int x = t[k], y = t[k + 1 == m ? 0 : k + 1];
                int delta = du[x] + du[y] - D[x * n + y];
                if (delta < b1) { b2 = b1; b1 = delta; bp = k; }
                else if (delta < b2) b2 = delta;
            }
            if (m == 1) b2 = b1;
            b1 += C[u]; b2 += C[u];
            double score = p.alpha * (b2 - b1) - (1 - p.alpha) * b1;
            if (score > bestScore) { bestScore = score; bestU = u; bestPos = bp; }
        }
        t.insert(t.begin() + bestPos + 1, bestU);
        inT[bestU] = 1;
    }
}

void OwnSolver::solve(const Problem& problem, std::vector<int>& solution, std::mt19937& rng) {
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    auto elapsed = [&]() { return std::chrono::duration<double, std::milli>(Clock::now() - start).count(); };

    n = problem.getSize();
    K = problem.minLength();
    D.assign(n * n, 0);
    C.assign(n, 0);
    for (int a = 0; a < n; ++a) {
        C[a] = problem.getCosts()[a];
        for (int b = 0; b < n; ++b) D[a * n + b] = problem.getDist(a, b);
    }
    cand.assign(n, {});
    for (int a = 0; a < n; ++a) {
        std::vector<int> o;
        for (int b = 0; b < n; ++b) if (b != a) o.push_back(b);
        std::sort(o.begin(), o.end(), [&](int x, int y) {
            return D[a * n + x] + C[x] < D[a * n + y] + C[y];
        });
        o.resize(std::min<int>(p.candidates, static_cast<int>(o.size())));
        cand[a] = o;
    }
    pos.assign(n, -1);
    iterations = accepted = 0;

    std::vector<std::vector<int>> pop;
    std::vector<int> sc;
    auto contains = [&](int s) { return std::find(sc.begin(), sc.end(), s) != sc.end(); };

    int tries = 0;
    while (static_cast<int>(pop.size()) < p.populationSize && tries < 10 * p.populationSize) {
        ++tries;
        std::vector<int> t;
        if (getenv("OWN_RANDINIT")) { t.resize(n); std::iota(t.begin(),t.end(),0); std::shuffle(t.begin(),t.end(),rng); t.resize(K);} else {
        t.push_back(std::uniform_int_distribution<int>(0, n - 1)(rng));
        repair(t, rng); }
        int s0 = eval(t);
        localSearch(t, rng);
        int s = eval(t);
        if (getenv("OWN_DEBUG")) { std::vector<int> q=t; std::sort(q.begin(),q.end()); fprintf(stderr,"init %d -> %d size %zu uniq %d\n", s0, s, t.size(), (int)(std::unique(q.begin(),q.end())-q.begin())); }
        if (contains(s)) continue;
        pop.push_back(t);
        sc.push_back(s);
    }
    initialBest = *std::min_element(sc.begin(), sc.end());
    const int P = static_cast<int>(pop.size());

    std::uniform_real_distribution<double> U(0, 1);
    std::uniform_int_distribution<int> pd(0, P - 1);
    std::vector<char> inB(n * n, 0);
    std::vector<int> child, activeList;
    std::vector<char> removed(n, 0);

    while (elapsed() < p.timeMs) {
        ++iterations;
        int a = pd(rng);
        child.clear();
        activeList.clear();
        bool fullLS = false;
        if (U(rng) < p.recombProb && P > 1) {
            int b = pd(rng);
            while (b == a) b = pd(rng);
            fullLS = true;
            const auto& A = pop[a];
            const auto& B = pop[b];
            for (int k = 0; k < K; ++k) {
                int x = B[k], y = B[(k + 1) % K];
                inB[x * n + y] = inB[y * n + x] = 1;
            }
            for (int k = 0; k < K; ++k) {
                int v = A[k];
                int nx = A[(k + 1) % K], pv = A[(k - 1 + K) % K];
                if (inB[v * n + nx] || inB[pv * n + v]) child.push_back(v);
            }
            for (int k = 0; k < K; ++k) {
                int x = B[k], y = B[(k + 1) % K];
                inB[x * n + y] = inB[y * n + x] = 0;
            }
        } else if (U(rng) < p.pertProb) {
            child = pop[a];
            std::vector<char> inC(n, 0);
            for (int v : child) inC[v] = 1;
            for (int k = 0; k < p.strength; ++k) {
                if (p.localPert) {
                    // a random move inside the candidate neighbourhood of a random node
                    int x = std::uniform_int_distribution<int>(0, K - 1)(rng);
                    int v = child[x];
                    const auto& cl = cand[v];
                    int c = cl[std::uniform_int_distribution<int>(0, static_cast<int>(cl.size()) - 1)(rng)];
                    if (inC[c]) {
                        int y = static_cast<int>(std::find(child.begin(), child.end(), c) - child.begin());
                        int lo = std::min(x, y) + 1, hi = std::max(x, y);
                        if (lo <= hi) std::reverse(child.begin() + lo, child.begin() + hi + 1);
                        activeList.push_back(v); activeList.push_back(c);
                        activeList.push_back(child[(lo - 1 + K) % K]); activeList.push_back(child[(hi + 1) % K]);
                        activeList.push_back(child[lo % K]); activeList.push_back(child[hi]);
                    } else {
                        int r = (x + (U(rng) < 0.5 ? 1 : K - 1)) % K;
                        inC[child[r]] = 0; inC[c] = 1; child[r] = c;
                        activeList.push_back(c); activeList.push_back(v);
                        activeList.push_back(child[(r - 1 + K) % K]); activeList.push_back(child[(r + 1) % K]);
                    }
                } else if (U(rng) < 0.5) {
                    int x = std::uniform_int_distribution<int>(0, K - 1)(rng);
                    int y = std::uniform_int_distribution<int>(0, K - 1)(rng);
                    if (x > y) std::swap(x, y);
                    std::reverse(child.begin() + x, child.begin() + y + 1);
                    activeList.push_back(child[x]); activeList.push_back(child[y]);
                    activeList.push_back(child[(x - 1 + K) % K]); activeList.push_back(child[(y + 1) % K]);
                } else {
                    int x = std::uniform_int_distribution<int>(0, K - 1)(rng);
                    int u;
                    do { u = std::uniform_int_distribution<int>(0, n - 1)(rng); } while (inC[u]);
                    inC[child[x]] = 0; inC[u] = 1; child[x] = u;
                    activeList.push_back(u);
                    activeList.push_back(child[(x - 1 + K) % K]); activeList.push_back(child[(x + 1) % K]);
                }
            }
            for (int v : child) if (!inC[v]) {}
            std::vector<int> act;
            for (int v : activeList) if (inC[v]) act.push_back(v);
            activeList.swap(act);
        } else {
            const auto& A = pop[a];
            int total = static_cast<int>(K * (p.destroyMin + (p.destroyMax - p.destroyMin) * U(rng)));
            int chains = std::uniform_int_distribution<int>(1, 5)(rng);
            std::fill(removed.begin(), removed.end(), 0);
            int left = total;
            for (int ch = 0; ch < chains && left > 0; ++ch) {
                int len = ch == chains - 1 ? left : std::max(1, total / chains);
                int st = std::uniform_int_distribution<int>(0, K - 1)(rng);
                for (int k = 0; k < len; ++k) {
                    int v = A[(st + k) % K];
                    if (!removed[v]) { removed[v] = 1; --left; }
                }
            }
            for (int v : A) if (!removed[v]) child.push_back(v);
        }
        if (static_cast<int>(child.size()) < K) {
            repair(child, rng);
            if (!fullLS) {
                const auto& A = pop[a];
                for (int k = 0; k < K; ++k) {
                    int x = A[k], y = A[(k + 1) % K];
                    inB[x * n + y] = inB[y * n + x] = 1;
                }
                for (int k = 0; k < K; ++k) {
                    int x = child[k], y = child[(k + 1) % K];
                    if (!inB[x * n + y]) { activeList.push_back(x); activeList.push_back(y); }
                }
                for (int k = 0; k < K; ++k) {
                    int x = A[k], y = A[(k + 1) % K];
                    inB[x * n + y] = inB[y * n + x] = 0;
                }
            }
        }
        localSearch(child, rng, activeList);
        int s = eval(child);
        if (contains(s)) continue;
        int w = static_cast<int>(std::max_element(sc.begin(), sc.end()) - sc.begin());
        if (s < sc[w]) {
            pop[w] = child;
            sc[w] = s;
            ++accepted;
        }
    }
    int b = static_cast<int>(std::min_element(sc.begin(), sc.end()) - sc.begin());
    solution = pop[b];
}
