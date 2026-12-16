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
const vector<T> DIRS = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

class PathFinder {
  public:
    void add(const Region& reg) {
        regions_.push_back(reg);
    }

    long long solve() {
        long long res = 1;
        for (auto& reg : regions_) {
            long long curr = solve_one_(reg);
            // cout << curr << endl;
            res *= curr;
        }
        return res;
    }

  private:
    vector<Region> regions_;

    vector<T> key_(const unordered_set<T, THash>& bots) {
        vector<T> key(bots.begin(), bots.end());
        sort(key.begin(), key.end());
        return key;
    }

    long long solve_one_(Region& reg) {
        const int ROWS = reg.size(), COLS = reg[0].size();
        map<vector<T>, long long> cache; // state -> fewest moves found so far

        // each robot lives in its own walled-off area. for every pair of
        // areas, find exactly how many broadcasts it takes to get those
        // two robots into shelters together, from every pair of cells. the
        // whole group needs at least as many as its worst pair.

        // area[r][c] = which maze the cell belongs to
        vector<vector<int>> area(ROWS, vector<int>(COLS, -1));

        // cells[x] = list of cells in maze x
        vector<vector<T>> cells;

        // simple bfs floodfill
        for (int r = 0; r < ROWS; ++r) {
            for (int c = 0; c < COLS; ++c) {
                if (reg[r][c] == '#' || area[r][c] != -1) {
                    continue;
                }
                int id = cells.size();
                cells.push_back({});
                queue<T> q;
                q.emplace(r, c);
                area[r][c] = id;
                while (!q.empty()) {
                    auto [cr, cc] = q.front();
                    q.pop();
                    cells[id].emplace_back(cr, cc);
                    for (const auto& [dr, dc] : DIRS) {
                        int nr = cr + dr, nc = cc + dc;
                        if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS ||
                            reg[nr][nc] == '#' || area[nr][nc] != -1) {
                            continue;
                        }
                        area[nr][nc] = id;
                        q.emplace(nr, nc);
                    }
                }
            }
        }

        // index of each cell inside its area
        // local[r][c] = the cell's position in cells[a] within its own maze
        // helps to store small per-maze tables instead of whole-board
        vector<vector<int>> local(ROWS, vector<int>(COLS, -1));
        for (const auto& cs : cells) {
            for (size_t i = 0; i < cs.size(); ++i) {
                local[cs[i].first][cs[i].second] = i;
            }
        }

        // step[x][i][d] = where a robot on cell i of area x ends up after
        // broadcast d
        const int A = cells.size();
        vector<vector<array<int, 4>>> step(A);
        for (int a = 0; a < A; ++a) {
            step[a].resize(cells[a].size());
            for (size_t i = 0; i < cells[a].size(); ++i) {
                auto [r, c] = cells[a][i];
                for (int d = 0; d < 4; ++d) {
                    int nr = r + DIRS[d].first, nc = c + DIRS[d].second;
                    bool wall = nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS ||
                                reg[nr][nc] == '#';
                    step[a][i][d] = wall ? i : local[nr][nc];
                }
            }
        }

        // pairDist[{a, b}][i*size(b) + j] = fewest broadcasts to get robots
        // on cell i of area a and cell j of area b both into shelters,
        // found by a bfs backwards from "both in a shelter"
        // i*size(b) + j squashes the pair (i,j) into one index
        const int INF = INT_MAX;
        map<T, vector<int>> pairDist;
        for (int a = 0; a < A; ++a) {
            for (int b = a + 1; b < A; ++b) {
                int na = cells[a].size(), nb = cells[b].size();
                vector<vector<int>> back(na * nb); // reversed edges
                for (int i = 0; i < na; ++i) {
                    for (int j = 0; j < nb; ++j) {
                        for (int d = 0; d < 4; ++d) {
                            int nxt_i = step[a][i][d], nxt_j = step[b][j][d];
                            int to = nxt_i * nb + nxt_j;
                            back[to].push_back(i * nb + j);
                        }
                    }
                }
                vector<int> dist(na * nb, INF);
                queue<int> q;
                for (int i = 0; i < na; ++i) {
                    for (int j = 0; j < nb; ++j) {
                        auto [ar, ac] = cells[a][i];
                        auto [br, bc] = cells[b][j];

                        // bfs from shelter
                        if (reg[ar][ac] == 'S' && reg[br][bc] == 'S') {
                            dist[i * nb + j] = 0;
                            q.push(i * nb + j);
                        }
                    }
                }
                while (!q.empty()) {
                    int s = q.front();
                    q.pop();
                    for (int p : back[s]) {
                        if (dist[p] == INF) {
                            dist[p] = dist[s] + 1;
                            q.push(p);
                        }
                    }
                }
                pairDist[{a, b}] = std::move(dist);
            }
        }

        // h = the worst pair. INF means some pair can never both finish
        auto h = [&](const unordered_set<T, THash>& bots) -> long long {
            vector<T> v(bots.begin(), bots.end());
            long long worst = 0;
            for (size_t x = 0; x < v.size(); ++x) {
                for (size_t y = x + 1; y < v.size(); ++y) {
                    // for each pair of bots, find which area
                    // and cell each is on. then lookup pairDist to find out
                    // the distance it requires for both to reach the shelter

                    int a = area[v[x].first][v[x].second];
                    int b = area[v[y].first][v[y].second];
                    int i = local[v[x].first][v[x].second];
                    int j = local[v[y].first][v[y].second];
                    if (a > b) {
                        swap(a, b);
                        swap(i, j);
                    }
                    int d = pairDist[{a, b}][i * cells[b].size() + j];

                    // this state is invalid
                    if (d == INF) {
                        return INF;
                    }

                    worst = max<long long>(worst, d);
                }
            }
            return worst;
        };

        auto bfs = [&](unordered_set<T, THash> start) -> long long {
            // A*: always expand the state with the smallest
            // (moves so far + lower bound on moves left)
            // get<0>: f. moves so far (dist) + estimated moves left (h)
            // get<1>: g. moves so far to reach this state (dist)
            // get<2>: state. where every robot currently is at
            using Item = tuple<long long, long long, unordered_set<T, THash>>;
            auto cmp = [](const Item& x, const Item& y) {
                return get<0>(x) > get<0>(y);
            };
            priority_queue<Item, vector<Item>, decltype(cmp)> q(cmp);
            q.emplace(h(start), 0, start);
            cache[key_(start)] = 0;

            while (!q.empty()) {
                auto [f, dist, bots] = q.top();
                q.pop();
                if (dist > cache[key_(bots)]) {
                    continue; // already reached this state in fewer moves
                }
                bool home = all_of(bots.begin(), bots.end(), [&](const T& p) {
                    return reg[p.first][p.second] == 'S';
                });
                if (home) {
                    // first time a finished state comes off the queue, it
                    // has the fewest moves
                    return dist;
                }

                for (const auto& [dr, dc] : DIRS) {
                    int moved = 0;
                    unordered_set<T, THash> new_bots;
                    for (const auto& p : bots) {
                        int r = p.first, c = p.second;
                        int nr = r + dr, nc = c + dc;

                        // cout << "r=" << r << ",c=" << c << endl;
                        // cout << "nr=" << nr << ",nc=" << nc << endl;

                        if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS ||
                            reg[nr][nc] == '#') {
                            new_bots.insert(p);
                            continue;
                        }

                        auto new_pos = make_pair(nr, nc);
                        if (auto bot_it = bots.find(new_pos);
                            bot_it != bots.end()) {
                            // another bot is currently at that position
                            new_bots.insert(p);
                            continue;
                        }

                        // else, this bot is moved
                        ++moved;
                        new_bots.insert(make_pair(nr, nc));
                    }

                    if (moved == 0) {
                        // no bots moved in this direction
                        continue;
                    }

                    // some bots moved. skip it unless it's new or we got
                    // here in fewer moves than before
                    auto key = key_(new_bots);
                    if (auto it = cache.find(key);
                        it != cache.end() && it->second <= dist + 1) {
                        continue;
                    }
                    long long lb = h(new_bots);
                    if (lb == INF) {
                        continue; // can never get everyone home from here
                    }
                    cache[key] = dist + 1;
                    q.emplace(dist + 1 + lb, dist + 1, new_bots);
                }
            }

            return 1e9; // no way to get every bot into a shelter
        };

        unordered_set<T, THash> bots;
        for (int r = 0; r < ROWS; ++r) {
            for (int c = 0; c < COLS; ++c) {
                if (reg[r][c] == '@') {
                    bots.insert(make_pair(r, c));
                }
            }
        }

        long long ans = bfs(bots);
        return ans;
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