#include <bits/stdc++.h>
#include <z3++.h>
using namespace std;

using C = pair<int, int>; // x, y
using Pos = const string&;

class ShovelFinder {
  public:
    C getShovel() {
        return solve("SHOVEL");
    }

    C getX() {
        return solve("X");
    };

    // c = (x, y)
    void addPos(Pos c, int x, int y) {
        auto& [cx, cy] = var(c);
        solver_.add(cx == x && cy == y);
    }

    // dst = (from.x + dx, from.y + dy)
    void addFrom(Pos dst, Pos from, int dx, int dy) {
        auto& [dstX, dstY] = var(dst);
        auto& [fromX, fromY] = var(from);
        solver_.add(dstX == fromX + dx && dstY == fromY + dy);
    }

    // dst = ((fromA.x + fromB.x)/2, (fromA.y + fromB.y)/2)
    // 2*dst = (fromA.x + fromB.x, fromA.y + fromB.y)
    void addBetween(Pos dst, Pos fromA, Pos fromB) {
        auto& [dstX, dstY] = var(dst);
        auto& [aX, aY] = var(fromA);
        auto& [bX, bY] = var(fromB);
        solver_.add(2 * dstX == aX + bX && 2 * dstY == aY + bY);
    }

  private:
    z3::context ctx_;
    z3::solver solver_{ctx_};

    // name -> expr
    unordered_map<string, pair<z3::expr, z3::expr>> vars_;

    pair<z3::expr, z3::expr>& var(Pos name) {
        auto it = vars_.find(name);
        if (it == vars_.end()) {
            auto x = ctx_.real_const((name + ".x").c_str());
            auto y = ctx_.real_const((name + ".y").c_str());
            it = vars_.emplace(name, make_pair(x, y)).first;
        }
        return it->second;
    }

    C solve(Pos name) {
        if (!vars_.contains(name)) {
            cerr << name << " is not in the input" << endl;
            return {0, 0};
        }
        if (solver_.check() != z3::sat) {
            cerr << "the rules contradict each other" << endl;
            return {0, 0};
        }

        auto model = solver_.get_model();
        auto& [x, y] = var(name);

        return {(int)lround(model.eval(x).as_double()),
                (int)lround(model.eval(y).as_double())};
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