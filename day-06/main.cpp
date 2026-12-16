#include <bits/stdc++.h>
using namespace std;

using Coords = pair<long long, long long>;

constexpr Coords it1 = {47, 30}, it2 = {29, 59}, it3 = {56, 35};
constexpr Coords ex1 = {11, 20}, ex2 = {10, 22}, ex3 = {12, 20};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    unordered_map<int, vector<int>> g;
    unordered_map<int, int> deg;
    unordered_map<int, int> dist;
    string x;
    while (cin >> x) {
        auto dash = x.find('-');
        int u = stoi(x.substr(0, dash));

        string curr;
        for (size_t i = dash + 1; i < x.size(); ++i) {
            if (x[i] == ',') {
                int v = stoi(curr);
                g[u].push_back(v);
                g[v].push_back(u);
                deg[u]++;
                deg[v]++;
                curr.clear();
            } else {
                curr += x[i];
            }
        }
        if (!curr.empty()) {
            int v = stoi(curr);
            g[u].push_back(v);
            g[v].push_back(u);
            deg[u]++;
            deg[v]++;
        }
    }

    auto bfs = [&](int src) {
        unordered_map<int, int> d;
        queue<int> q;
        q.push(src);
        d[src] = 0;

        while (!q.empty()) {
            int node = q.front();
            q.pop();

            for (const auto ngb : g[node]) {
                if (auto it = d.find(ngb); it != d.end()) {
                    continue;
                }
                d[ngb] = d[node] + 1;
                q.push(ngb);
            }
        }
        return d;
    };

    // a = (0, 0)
    int a = -1;
    for (const auto& [u, d] : deg) {
        if (d == 2) {
            a = u;
            break;
        }
    }
    auto distA = bfs(a);

    // n = side length - 1. opposite corner is 2n away from a
    int n = 0;
    for (const auto& [u, d] : distA) {
        n = max(n, d);
    }
    n /= 2;

    // b = (n, 0)
    int b = -1;
    for (const auto& [u, d] : deg) {
        if (d == 2 && distA[u] == n) {
            b = u;
            break;
        }
    }
    auto distB = bfs(b);

    // distA = cx + cy, distB = (n - cx) + cy
    // distA + distb = cx+cy + n-cx + cy = n + 2cy
    // cy == (distA+distB - n) / 2
    // cx = distA - cy
    unordered_map<int, Coords> pos;
    for (const auto& [u, da] : distA) {
        long long cy = (da + distB[u] - n) / 2;
        long long cx = da - cy;
        pos[u] = {cx, cy};
    }

    // part 1
    queue<int> q;
    for (const auto& [u, d] : deg) {
        if (d < 4) {
            q.push(u);
            dist[u] = 0;
        }
    }

    while (!q.empty()) {
        int node = q.front();
        q.pop();

        for (auto ngb : g[node]) {
            if (auto it = dist.find(ngb); it != dist.end()) {
                continue;
            }
            dist[ngb] = dist[node] + 1;
            q.push(ngb);
        }
    }

    int res = 0;
    int ans = 0;
    for (const auto& [node, d] : deg) {
        if (d != 4)
            continue;
        if (dist[node] > res) {
            res = dist[node];
            ans = node;
        }
    }

    cout << "part1=" << ans << endl;

    // find the rotations and flips that gives correct coords
    const bool isExample = n < 10;
    const Coords t1 = isExample ? ex1 : it1;
    const Coords t2 = isExample ? ex2 : it2;
    const Coords t3 = isExample ? ex3 : it3;
    const int target = isExample ? 7 : 2026;

    auto sub = [](Coords p, Coords q) -> Coords {
        return {p.first - q.first, p.second - q.second};
    };

    vector<function<Coords(Coords)>> orients = {
        [](Coords p) -> Coords { return {p.first, p.second}; },
        [](Coords p) -> Coords { return {-p.second, p.first}; },
        [](Coords p) -> Coords { return {-p.first, -p.second}; },
        [](Coords p) -> Coords { return {p.second, -p.first}; },
        [](Coords p) -> Coords { return {p.second, p.first}; },
        [](Coords p) -> Coords { return {-p.first, p.second}; },
        [](Coords p) -> Coords { return {-p.second, -p.first}; },
        [](Coords p) -> Coords { return {p.first, -p.second}; },
    };

    const auto p1 = pos[1];

    // offset from p1 to p2 and p3
    const auto d2 = sub(pos[2], p1);
    const auto d3 = sub(pos[3], p1);

    // offsets from t1 to t2 and t3
    const auto e2 = sub(t2, t1);
    const auto e3 = sub(t3, t1);

    // find the correct offset
    for (const auto& f : orients) {
        if (f(d2) != e2 || f(d3) != e3) {
            continue;
        }
        auto [dx, dy] = f(sub(pos[target], p1));
        cout << "ans=" << t1.first + dx << "," << t1.second + dy << endl;
        return 0;
    }

    return 0;
}