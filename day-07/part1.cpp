#include <bits/stdc++.h>
using namespace std;

using C = pair<int, int>;                // x, y
using F = function<C(const vector<C>&)>; // gets the deps' coords in the
                                         // same order as the names in T
using T = pair<vector<string>, F>;       // deps to compute dst

using Pos = const string&;

class ShovelFinder {
  public:
    C getShovel() {
        resolve("SHOVEL");
        return pos_["SHOVEL"];
    }

    C getX() {
        resolve("X");
        return pos_["X"];
    };

    void addPos(Pos c, int x, int y) {
        pos_[c] = make_pair(x, y);
    }

    /**
    dst = (from.x + dx, from.y + dy)
    from = (dst.x - dx, dst.y - dy)
    */
    void addFrom(Pos dst, Pos from, int dx, int dy) {
        if (auto it = pos_.find(from); it == pos_.end()) {
            auto try_resolve = resolve(from);
            if (try_resolve.has_value()) {
                int x = try_resolve->first, y = try_resolve->second;
                addPos(dst, x + dx, y + dy);
                return;
            }

            F fun = [dx, dy](const vector<C>& cs) -> C {
                return {cs[0].first + dx, cs[0].second + dy};
            };
            deps_[dst].emplace_back(vector<string>{from}, fun);

            F funFrom = [dx, dy](const vector<C>& cs) -> C {
                return {cs[0].first - dx, cs[0].second - dy};
            };
            deps_[from].emplace_back(vector<string>{dst}, funFrom);
        } else {
            int x = it->second.first, y = it->second.second;
            addPos(dst, x + dx, y + dy);
        }
    }

    /**
    dst = ((fromA.x + fromB.x)/2, (fromA.y + fromB.y)/2)
    */
    void addBetween(Pos dst, Pos fromA, Pos fromB) {
        if (auto it1 = pos_.find(fromA), it2 = pos_.find(fromB);
            it1 == pos_.end() || it2 == pos_.end()) {

            auto try_resolveA = resolve(fromA);
            auto try_resolveB = resolve(fromB);

            if (try_resolveA.has_value() && try_resolveB.has_value()) {
                C c1 = *try_resolveA;
                C c2 = *try_resolveB;
                auto [x, y] = midPt(c1, c2);
                addPos(dst, x, y);
                return;
            }

            F fun = [this](const vector<C>& cs) {
                C c1 = cs[0];
                C c2 = cs[1];
                return midPt(c1, c2);
            };
            deps_[dst].emplace_back(vector<string>{fromA, fromB}, fun);

            F funAB = [](const vector<C>& cs) {
                C _dst = cs[0];
                C _from = cs[1];

                int x = 2 * _dst.first - _from.first;
                int y = 2 * _dst.second - _from.second;
                return make_pair(x, y);
            };
            deps_[fromA].emplace_back(vector<string>{dst, fromB}, funAB);
            deps_[fromB].emplace_back(vector<string>{dst, fromA}, funAB);
        } else {
            C c1 = it1->second;
            C c2 = it2->second;
            auto [x, y] = midPt(c1, c2);
            addPos(dst, x, y);
        }
    }

  private:
    unordered_map<string, C> pos_;
    unordered_map<string, vector<T>> deps_;
    unordered_set<string> resolving_; // currently being resolved

    C midPt(const C& c1, const C& c2) {
        int x1 = c1.first, y1 = c1.second;
        int x2 = c2.first, y2 = c2.second;
        int x = (x1 + x2) / 2, y = (y1 + y2) / 2;
        return make_pair(x, y);
    }

    optional<C> resolve(Pos pos) {
        if (auto it = pos_.find(pos); it != pos_.end()) {
            return it->second;
        }

        // currently being resolved
        if (resolving_.contains(pos)) {
            return nullopt;
        }

        if (auto it = deps_.find(pos); it == deps_.end()) {
            // no dependencies yet
            return nullopt;
        } else {
            resolving_.insert(pos);
            for (const auto& dep : it->second) {
                vector<C> in_resolved;
                bool valid = true;
                for (const auto& other : dep.first) {
                    auto other_resolved = resolve(other);
                    if (!other_resolved.has_value()) {
                        valid = false;
                        break;
                    } else {
                        in_resolved.push_back(*other_resolved);
                    }
                }
                if (valid) {
                    auto fun = dep.second;
                    auto res = fun(in_resolved);
                    pos_[pos] = res;
                    resolving_.erase(pos);
                    return res;
                }
            }
            resolving_.erase(pos);
        }

        return nullopt;
    }
};

class Cli {
  public:
    void processLine(ShovelFinder& sf, const string& line) {
        auto parts = split_(line);
        int n = parts.size();

        string dst = parts[0];
        if (parts[2] == "at") {
            auto [x, y] = getCoords(parts[n - 1]);
            sf.addPos(dst, x, y);
            return;
        }

        if (parts[n - 2] == "from") {
            auto [x, y] = getCoords(parts[n - 3]);
            string from = parts[n - 1];
            sf.addFrom(dst, from, x, y);
            return;
        }

        if (parts[2] == "between") {
            string src1 = parts[n - 3];
            string src2 = parts[n - 1];
            sf.addBetween(dst, src1, src2);
            return;
        }
    }

  private:
    vector<string> split_(const string& line, char sep = ' ') {
        string curr;
        vector<string> res;
        for (char c : line) {
            if (c == sep) {
                res.push_back(curr);
                curr.clear();
            } else {
                curr += c;
            }
        }

        if (!curr.empty()) {
            res.push_back(curr);
        }

        return res;
    }

    pair<int, int> getCoords(string loc) {
        auto coords = split_(loc, ',');
        int x = stoi(coords[0]);
        int y = stoi(coords[1]);

        return {x, y};
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    ShovelFinder sf;
    Cli cli;
    string line;

    while (getline(cin, line)) {
        if (line.empty()) {
            continue;
        }
        cli.processLine(sf, line);
    }

    auto [x, y] = sf.getX();
    string res = to_string(x) + "," + to_string(y);
    cout << "res=" << res << endl;

    return 0;
}