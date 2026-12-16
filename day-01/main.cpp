#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<long long> a;
    unordered_map<int, int> freq;
    map<int, list<int>, greater<int>> f_freq;
    unordered_map<int, list<int>::iterator> it_map;

    long long x;
    while (cin >> x) {
        auto it = it_map.find(x);
        if (it != it_map.end()) {
            f_freq[freq[x]].erase(it->second);
            if (f_freq[freq[x]].empty()) {
                f_freq.erase(freq[x]);
            }
        }

        freq[x]++;
        f_freq[freq[x]].push_back(x);
        auto new_it = prev(f_freq[freq[x]].end());
        it_map[x] = new_it;
    }

    int res = 0, i = 0;
    for (auto it = f_freq.begin(); it != f_freq.end(); ++it) {
        if (i >= 3)
            break;
        for (int x : it->second) {
            if (i >= 3) {
                break;
            }
            cout << x << ",";

            if (res == 0) {
                res = x;
                ++i;
                continue;
            }
            res *= x;
            ++i;
        }
    }

    int res2 = 0;
    i = 0;
    for (auto it = f_freq.rbegin(); it != f_freq.rend(); --it) {
        if (i >= 3)
            break;
        for (int x : it->second) {
            if (i >= 3) {
                break;
            }
            cout << x << ",";

            if (res2 == 0) {
                res2 = x;
                ++i;
                continue;
            }
            res2 *= x;
            ++i;
        }
    }

    cout << "res=" << res << endl;
    cout << "res2=" << res2 << endl;
    return 0;
}