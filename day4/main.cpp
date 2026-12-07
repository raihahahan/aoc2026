#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<string> ls;
    string x;
    while (cin >> x) {
        ls.push_back(x);
    }

    unordered_map<string, vector<string>> pats;
    int ans = 0;
    string item;

    for (const auto& it : ls) {
        item += it;
    }

    const size_t n = item.size();
    int res = -1;

    for (size_t p = 1; p <= n; ++p) {
        bool correct = true;
        for (size_t k = 0; k < p; ++k) {
            char curr = '\0';
            for (size_t j = 0; j * p + k < n; ++j) {
                if (curr == '\0' || curr == '?') {
                    curr = item[j * p + k];
                } else if (item[j * p + k] == '?') {
                    continue;
                } else if (item[j * p + k] != curr) {
                    correct = false;
                    break;
                }
            }
            if (!correct) {
                break;
            }
        }
        if (correct) {
            res = p;
            break;
        }
    }
    cout << res << endl;
    ans += res;

    cout << "ans=" << ans << endl;

    return 0;
    // roygbv
    // rgbrgbrgbr: rgb | rgb | rgb
    // ?rv: rv
    // o??v???y: o??v | ???y
    // ??bg?v??: ??bg?v | ??
    // ??b?????: ??b
    // ???:?
}