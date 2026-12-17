#include <bits/stdc++.h>
using namespace std;

struct Dep {
    vector<string> rec;
    vector<string> mun;
};

enum Side { N = 0, S = 1, E = 2, W = 3 };
constexpr long long NONE = -1;               // for disconnected doors
using Table = array<array<long long, 4>, 4>; // dist[from][to]
vector<pair<int, int>> DIRS = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

constexpr string to_string(Side s) {
    switch (s) {
    case Side::N:
        return "N";
    case Side::S:
        return "S";
    case Side::E:
        return "E";
    case Side::W:
        return "W";
    }
    return "Unknown";
};

class Solver {
  public:
    void add(char c, vector<string>&& rec, vector<string>&& mun) {
        Dep d{.rec = std::move(rec), .mun = std::move(mun)};
        if (n == 0) {
            n = d.rec.size();
        }
        rooms[c] = d;
    }

    long long solve() {
        unordered_map<char, Table> tables;
        Table table;
        for (const auto& [c, dep] : rooms) {
            table = baseTable(dep.mun);
            tables[c] = table;
        }

        unordered_map<char, Table> nxt_tables;
        for (int i = 0; i < 9; ++i) {
            for (const auto& [c, dep] : rooms) {
                table = compose(dep.rec, tables);
                nxt_tables[c] = table;
            }
            tables = std::move(nxt_tables);
        }

        return tables['T'][Side::W][Side::E];
    };

    void debug() {
        for (const auto& [c, dep] : rooms) {
            printf("Room: %c\n\n", c);
            for (const auto& s : dep.rec) {
                printf("%s\n", s.c_str());
            }
            printf("\n");
            for (const auto& s : dep.mun) {
                printf("%s\n", s.c_str());
            }

            printf("\nDepth 0 table:\n");
            auto table = baseTable(dep.mun);

            for (int i = 0; i < 4; ++i) {
                for (int j = i + 1; j < 4; ++j) {
                    Side s1 = static_cast<Side>(i);
                    Side s2 = static_cast<Side>(j);

                    printf("%s<->%s: %lld\n", to_string(s1).c_str(),
                           to_string(s2).c_str(), table[i][j]);
                }
            }

            for (int i = 0; i < 4; ++i) {
                for (int j = i + 1; j < 4; ++j) {
                    Side s1 = static_cast<Side>(i);
                    Side s2 = static_cast<Side>(j);

                    printf("%s<->%s: %lld\n", to_string(s1).c_str(),
                           to_string(s2).c_str(), table[i][j]);
                }
            }

            printf("\n");
        }
    };

  private:
    unordered_map<char, Dep> rooms;
    unordered_map<char, Table> tables;
    int n{0};

    vector<tuple<int, int, Side>> getCoords() {
        /*
        - N = (0, h, N)
        - S = (n−1, h, S)
        - E = (h, n−1, E).
        - W = (h, 0, W)
        */
        int h = n / 2;
        int N1 = 0, N2 = h;
        int S1 = n - 1, S2 = h;
        int E1 = h, E2 = n - 1;
        int W1 = h, W2 = 0;

        vector<tuple<int, int, Side>> coords = {{N1, N2, Side::N},
                                                {S1, S2, Side::S},
                                                {E1, E2, Side::E},
                                                {W1, W2, Side::W}};
        return coords;
    }

    Table baseTable(const vector<string>& mun) {
        Table table;
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) {
                if (i == j) {
                    table[i][j] = 0;
                } else {
                    table[i][j] = NONE;
                }
            }
        }

        auto coords = getCoords();

        for (const auto& [sr, sc, side] : coords) {
            queue<tuple<int, int, long long>> q; // r,c,d
            vector<vector<long long>> dist(vector(n, vector(n, LLONG_MAX)));

            q.emplace(sr, sc, 0);
            dist[sr][sc] = 0;

            while (!q.empty()) {
                auto [r, c, d] = q.front();
                q.pop();

                for (const auto& [dr, dc] : DIRS) {
                    int nr = r + dr, nc = c + dc;
                    if (nr < 0 || nr >= n || nc < 0 || nc >= n) {
                        continue;
                    }

                    if (mun[nr][nc] == '#') {
                        continue;
                    }

                    if (d + 1 < dist[nr][nc]) {
                        dist[nr][nc] = d + 1;
                        q.emplace(nr, nc, d + 1);
                    }
                }
            }

            for (const auto& [tr, tc, other] : coords) {
                if (dist[tr][tc] != LLONG_MAX) {
                    table[side][other] = dist[tr][tc];
                }
            }
        }

        return table;
    }

    Table compose(const vector<string>& rec,
                  const unordered_map<char, Table>& child) {
        auto id = [this](int i, int j, int side) {
            return (i * n + j) * 4 + side;
        };

        auto coords = getCoords();
        array<int, 4> door;
        for (const auto& [r, c, side] : coords) {
            door[side] = id(r, c, side);
        }

        // leaving a child through side s: (dr, dc, side you arrive at)
        array<tuple<int, int, Side>, 4> step;
        step[Side::N] = {-1, 0, Side::S};
        step[Side::S] = {1, 0, Side::N};
        step[Side::E] = {0, 1, Side::W};
        step[Side::W] = {0, -1, Side::E};

        Table table;
        for (int from = 0; from < 4; ++from) {
            vector<long long> dist(n * n * 4, LLONG_MAX);
            using Item = pair<long long, int>; // (dist, node)
            priority_queue<Item, vector<Item>, greater<>> pq;
            dist[door[from]] = 0;
            pq.emplace(0, door[from]);

            while (!pq.empty()) {
                auto [d, u] = pq.top();
                pq.pop();
                if (d > dist[u]) {
                    continue; // outdated entry
                }

                int s = u % 4, r = u / 4 / n, c = u / 4 % n;
                auto relax = [&](int v, long long w) {
                    if (d + w < dist[v]) {
                        dist[v] = d + w;
                        pq.emplace(dist[v], v);
                    }
                };

                // 1. go to this child's other doors, using its table
                const Table& t = child.at(rec[r][c]);
                for (int s2 = 0; s2 < 4; ++s2) {
                    if (s2 != s && t[s][s2] != NONE) {
                        relax(id(r, c, s2), t[s][s2]);
                    }
                }

                // 2. go out through this door into the next child. 1 step
                auto [dr, dc, arrive] = step[s];
                int nr = r + dr, nc = c + dc;
                if (nr >= 0 && nr < n && nc >= 0 && nc < n) {
                    relax(id(nr, nc, arrive), 1);
                }
            }

            for (int to = 0; to < 4; ++to) {
                table[from][to] =
                    (dist[door[to]] == LLONG_MAX) ? NONE : dist[door[to]];
            }
        }
        return table;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<long long> a;
    string line;
    vector<string> rec;
    vector<string> mun;
    Solver s;

    char c = '\0';
    int idx = 0;
    bool stop = false;
    while (true) {
        if (stop) {
            break;
        }

        int pos = idx % 3;

        switch (pos) {
        case 0:
            if (!getline(cin, line)) {
                stop = true;
                break;
            }
            c = line.substr(6, 1)[0];
            getline(cin, line); // consume empty line
            ++idx;
            continue;
        case 1:
            while (getline(cin, line) && !line.empty()) {
                rec.push_back(line);
            }
            ++idx;
            continue;

        case 2:
            while (getline(cin, line) && !line.empty()) {
                mun.push_back(line);
            }
            s.add(c, std::move(rec), std::move(mun));
            rec = vector<string>{};
            mun = vector<string>{};
            ++idx;

            // consume second blank line between rooms
            if (!getline(cin, line)) {
                stop = true;
            }
            continue;
        }
    }

    auto res = s.solve();
    cout << "res=" << res << endl;
    return 0;
}