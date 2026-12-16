#include <bits/stdc++.h>
using namespace std;
using Region = vector<string>;
using T = pair<int, int>;
struct THash {
    size_t operator()(const T& a) const {
        auto h1 = hash<int>{}(a.first);
        auto h2 = hash<int>{}(a.second);
        return (h1 << 3) ^ (h2 << 5);
    }
};
const vector<pair<int, int>> DIRS = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

class PathFinder {
  public:
    void add(const Region& reg) {
        regions_.push_back(reg);
    }

    long long solve() {
        long long res = 1;
        for (auto& reg : regions_) {
            long long curr = solve_one_(reg);
            cout << curr << endl;
            res *= curr;
        }
        return res;
    }

  private:
    vector<Region> regions_;

    long long solve_one_(Region& reg) {
        const int ROWS = reg.size(), COLS = reg[0].size();

        auto bfs = [&](int row, int col) {
            queue<tuple<int, int, int>> q; // r, c, moved
            unordered_set<T, THash> seen;
            q.emplace(row, col, 0);

            while (!q.empty()) {
                auto [r, c, moved] = q.front();
                q.pop();

                if (reg[r][c] == 'S') {
                    reg[r][c] = '@';
                    reg[row][col] = '.';
                    cout << "row=" << row << ",col=" << col
                         << ",moved=" << moved << endl;
                    return moved;
                }

                for (const auto& [dr, dc] : DIRS) {
                    int nr = r + dr, nc = c + dc;
                    if (nr >= ROWS || nr < 0 || nc >= COLS || nc < 0) {
                        continue;
                    }

                    auto key = make_pair(nr, nc);
                    if (auto it = seen.find(key); it != seen.end()) {
                        continue;
                    }

                    if (reg[nr][nc] == '#' || reg[nr][nc] == '@') {
                        continue;
                    }

                    seen.insert(key);
                    q.emplace(nr, nc, moved + 1);
                }
            }

            return 0;
        };

        long long res = 0;

        for (int r = 0; r < ROWS; ++r) {
            for (int c = 0; c < COLS; ++c) {
                if (reg[r][c] == '@') {
                    res += bfs(r, c);
                }
            }
        }
        return res;
    };
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<string> a;
    string line;
    PathFinder pf;

    while (getline(cin, line)) {
        if (line.empty()) {
            if (!a.empty()) {
                pf.add(a);
                a.clear();
            }
        } else {
            a.push_back(line);
        }
    }

    if (!a.empty()) {
        pf.add(a);
        a.clear();
    }

    long long res = pf.solve();
    cout << "res=" << res << endl;
    return 0;
}