#include <bits/stdc++.h>
using namespace std;

struct Cmp {
    bool operator()(char a, char b) const {
        constexpr string_view order = "rvbgyo";
        return order.find(a) < order.find(b);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string x;
    cin >> x;

    char curr = 'r';
    // roygbv
    unordered_map<char, int> pos{{'r', 0}, {'o', 1}, {'y', 2},
                                 {'g', 3}, {'b', 4}, {'v', 5}};

    int res = 0;
    auto compute = [&](char nxt) {
        if (pos[curr] < pos[nxt]) {
            res += pos[nxt] - pos[curr];
        } else {
            res += 6 - pos[curr] + pos[nxt];
        }
        curr = nxt;
    };

    sort(x.begin(), x.end(), Cmp{});
    cout << x << endl;

    for (char c : x) {
        compute(c);
    }

    cout << res << endl;
}