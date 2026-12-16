#include <bits/stdc++.h>
using namespace std;

struct Shape {
    char ch;
    bool up, down, left, right;
};

constexpr Shape shapes[] = {
    {'|', true, true, false, false}, {'-', false, false, true, true},
    {'F', false, true, false, true}, {'7', false, true, true, false},
    {'L', true, false, false, true}, {'J', true, false, true, false},
};

unordered_map<char, int> timeTaken = {{'|', 2}, {'-', 3},  {'F', 5},
                                      {'7', 7}, {'L', 11}, {'J', 13}};

class PcbSolver {
  public:
    PcbSolver(vector<string>&& grid)
        : grid_{std::move(grid)}, ROWS_{grid_.size()}, COLS_{grid_[0].size()} {
    }

    bool search() {
        auto saved = grid_;

        if (!solve() || hasSmallLoop_()) {
            grid_ = std::move(saved);
            return false;
        }

        // pick damaged tile with fewest options to guess on
        size_t br = ROWS_, bc = COLS_;
        vector<char> options;
        for (size_t r = 0; r < ROWS_; ++r) {
            for (size_t c = 0; c < COLS_; ++c) {
                if (grid_[r][c] != '.') {
                    continue;
                }
                auto p = deduce_(r, c);
                if (br == ROWS_ || p.all.size() < options.size()) {
                    br = r;
                    bc = c;
                    options = p.all;
                }
            }
        }

        // nothing left to guess and no small loops (i.e one big loop)
        if (br == ROWS_) {
            return true;
        }

        for (char ch : options) {
            auto before = grid_;
            grid_[br][bc] = ch;
            if (search()) {
                return true;
            }
            // backtrack
            grid_ = std::move(before);
        }

        // every option failed, so an earlier guess was wrong
        grid_ = std::move(saved);
        return false;
    }

    bool solve() {
        int changes = 0;

        while (true) {
            for (size_t r = 0; r < ROWS_; ++r) {
                for (size_t c = 0; c < COLS_; ++c) {
                    if (grid_[r][c] != '.') {
                        continue;
                    }

                    auto p = deduce_(r, c);

                    if (p.candidates == 0) {
                        return false;
                    }

                    if (!p.c.has_value() || *(p.c) == '\0') {
                        continue;
                    }

                    grid_[r][c] = *(p.c);
                    ++changes;
                }
            }

            if (changes == 0) {
                break;
            }

            changes = 0;
        }

        return true;
    }

    long long getPrintTime() {
        long long res = 0;

        for (size_t r = 0; r < ROWS_; ++r) {
            for (size_t c = 0; c < COLS_; ++c) {
                char tok = grid_[r][c];
                if (tok == '.' || tok == '#') {
                    continue;
                }

                res += timeTaken[tok] * (1 + r + 1000 * c);
            }
        }
        return res;
    }

    void print() {
        for (const auto& row : grid_) {
            cout << row << endl;
        }
    }

  private:
    vector<string> grid_;
    const size_t ROWS_;
    const size_t COLS_;
    struct T {
        optional<char> c;
        int candidates;
        // every possible shape for search() to guess from
        vector<char> all;
    };

    const Shape& shapeOf_(char ch) {
        for (const auto& s : shapes) {
            if (s.ch == ch) {
                return s;
            }
        }
        throw runtime_error(string("not a trace") + ch);
    }

    // true if some traces already form a closed loop that isn't the whole
    // board
    bool hasSmallLoop_() {
        size_t total = 0; // tiles that must end up as traces
        for (const auto& row : grid_) {
            total += count_if(row.begin(), row.end(),
                              [](char ch) { return ch != '#'; });
        }

        vector<vector<bool>> seen(ROWS_, vector<bool>(COLS_, false));
        for (size_t r = 0; r < ROWS_; ++r) {
            for (size_t c = 0; c < COLS_; ++c) {
                if (grid_[r][c] == '.' || grid_[r][c] == '#' || seen[r][c]) {
                    continue;
                }

                // walk every trace connected to this one
                size_t size = 0;
                bool closed = true; // stays true if no end leads to a '.'
                queue<pair<size_t, size_t>> q;
                q.emplace(r, c);
                seen[r][c] = true;

                while (!q.empty()) {
                    auto [cr, cc] = q.front();
                    q.pop();
                    ++size;

                    const Shape& s = shapeOf_(grid_[cr][cc]);
                    vector<pair<size_t, size_t>> ngbs;
                    if (s.up) {
                        ngbs.emplace_back(cr - 1, cc);
                    }
                    if (s.down) {
                        ngbs.emplace_back(cr + 1, cc);
                    }
                    if (s.left) {
                        ngbs.emplace_back(cr, cc - 1);
                    }
                    if (s.right) {
                        ngbs.emplace_back(cr, cc + 1);
                    }

                    for (auto [nr, nc] : ngbs) {
                        if (grid_[nr][nc] == '.') {
                            closed = false;
                            continue;
                        }
                        if (!seen[nr][nc]) {
                            seen[nr][nc] = true;
                            q.emplace(nr, nc);
                        }
                    }
                }

                if (closed && size < total) {
                    return true;
                }
            }
        }

        return false;
    }

    T deduce_(size_t r, size_t c) {
        // can connect: connecting this way is allowed
        bool u = canU_(r, c), d = canD_(r, c), l = canL_(r, c),
             rg = canR_(r, c);

        // must connect: the ngb is already a trace pointing here
        bool mu = u && grid_[r - 1][c] != '.';
        bool md = d && grid_[r + 1][c] != '.';
        bool ml = l && grid_[r][c - 1] != '.';
        bool mr = rg && grid_[r][c + 1] != '.';

        // cout << "r=" << r << ",c=" << c << endl;
        // cout << u << "," << d << "," << l << "," << rg << endl;

        char res = '\0';
        int candidates = 0;
        vector<char> all;
        for (const auto& s : shapes) {
            // every direction the shape uses has to be allowed
            if ((s.up && !u) || (s.down && !d) || (s.left && !l) ||
                (s.right && !rg)) {
                continue;
            }

            // and it has to use every direction it's forced into
            if ((mu && !s.up) || (md && !s.down) || (ml && !s.left) ||
                (mr && !s.right)) {
                continue;
            }

            res = s.ch;
            ++candidates;
            all.push_back(s.ch);
        }

        if (candidates != 1) {
            return T{nullopt, candidates, all};
        }

        return T{res, 1, all};
    }

    bool canL_(size_t r, size_t c) {
        if (c == 0) {
            return false;
        }

        char l = grid_[r][c - 1];
        return l == '-' || l == 'F' || l == 'L' || l == '.';
    }

    bool canR_(size_t r, size_t c) {
        if (c == COLS_ - 1) {
            return false;
        }

        char rg = grid_[r][c + 1];
        return rg == '-' || rg == '7' || rg == 'J' || rg == '.';
    }

    bool canU_(size_t r, size_t c) {
        if (r == 0) {
            return false;
        }

        char u = grid_[r - 1][c];
        return u == '|' || u == 'F' || u == '7' || u == '.';
    }

    bool canD_(size_t r, size_t c) {
        if (r == ROWS_ - 1) {
            return false;
        }

        char d = grid_[r + 1][c];
        return d == '|' || d == 'L' || d == 'J' || d == '.';
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<string> a;
    string x;
    while (cin >> x) {
        a.push_back(x);
    }

    PcbSolver pcb{std::move(a)};
    if (!pcb.search()) {
        cout << "no loop" << endl;
    }
    auto res = pcb.getPrintTime();

    pcb.print();
    cout << "res=" << res << endl;
    return 0;
}