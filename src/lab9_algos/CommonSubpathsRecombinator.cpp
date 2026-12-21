#include "CommonSubpathsRecombinator.h"

#include <algorithm>

void CommonSubpathsRecombinator::recombine(const Problem& problem, const std::vector<int>& parentA, const std::vector<int>& parentB, std::vector<int>& offspring, std::mt19937& rng) const {
    const int n = problem.getSize();
    std::vector<bool> inA(n, false), inB(n, false);
    for (int node : parentA) inA[node] = true;
    for (int node : parentB) inB[node] = true;

    std::vector<std::vector<int>> adjacency(n);
    std::vector<bool> common(n, false);
    for (int i = 0; i < n; ++i) common[i] = inA[i] && inB[i];

    for (size_t i = 0; i < parentA.size(); ++i) {
        int u = parentA[i];
        int v = parentA[(i + 1) % parentA.size()];
        if (!common[u] || !common[v]) continue;

        bool edgeInB = false;
        for (size_t j = 0; j < parentB.size(); ++j) {
            int x = parentB[j];
            int y = parentB[(j + 1) % parentB.size()];
            if ((x == u && y == v) || (x == v && y == u)) {
                edgeInB = true;
                break;
            }
        }
        if (edgeInB) {
            adjacency[u].push_back(v);
            adjacency[v].push_back(u);
        }
    }

    std::vector<bool> used(n, false);
    std::vector<std::vector<int>> subpaths;

    for (int start : parentA) {
        if (used[start] || !common[start]) continue;
        std::vector<int> component;
        std::vector<int> stack = {start};
        used[start] = true;
        while (!stack.empty()) {
            int u = stack.back();
            stack.pop_back();
            component.push_back(u);
            for (int v : adjacency[u]) {
                if (!used[v]) {
                    used[v] = true;
                    stack.push_back(v);
                }
            }
        }

        int first = component.front();
        for (int u : component) {
            if (adjacency[u].size() == 1) {
                first = u;
                break;
            }
        }

        std::vector<int> ordered;
        std::vector<bool> orderedUsed(n, false);
        int current = first;
        int previous = -1;
        while (current != -1 && !orderedUsed[current]) {
            orderedUsed[current] = true;
            ordered.push_back(current);
            int next = -1;
            for (int v : adjacency[current]) {
                if (v != previous && !orderedUsed[v]) {
                    next = v;
                    break;
                }
            }
            previous = current;
            current = next;
        }
        subpaths.push_back(std::move(ordered));
    }

    std::vector<bool> selected(n, false);
    int selectedCount = 0;
    for (const auto& subpath : subpaths) {
        for (int node : subpath) {
            if (!selected[node]) {
                selected[node] = true;
                ++selectedCount;
            }
        }
    }

    std::vector<int> freeNodes;
    for (int node = 0; node < n; ++node) {
        if (!selected[node]) freeNodes.push_back(node);
    }
    std::shuffle(freeNodes.begin(), freeNodes.end(), rng);

    int target = problem.minLength();
    for (int node : freeNodes) {
        if (selectedCount >= target) break;
        subpaths.push_back({node});
        selected[node] = true;
        ++selectedCount;
    }

    for (auto& subpath : subpaths) {
        if (rng() % 2 == 0) std::reverse(subpath.begin(), subpath.end());
    }
    std::shuffle(subpaths.begin(), subpaths.end(), rng);

    offspring.clear();
    offspring.reserve(target);
    for (const auto& subpath : subpaths) {
        offspring.insert(offspring.end(), subpath.begin(), subpath.end());
    }
    if (static_cast<int>(offspring.size()) > target) offspring.resize(target);
}