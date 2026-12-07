#include <bits/stdc++.h>
#define LIMIT 4
using namespace std;

class FM {
  public:
    void funAppend(int inp) {
        fns.push_back([&, inp](long long curr) -> long long {
            if (curr == 0) {
                return inp;
            } else {
                if (auto res = (curr * 10) + inp; !isExceedLimit(res)) {
                    return res;
                } else {
                    return curr;
                }
            }
        });
    }

    void funMul(int inp) {
        fns.push_back([&, inp](long long curr) {
            if (auto res = curr * inp; !isExceedLimit(res)) {
                return res;
            } else {
                return curr;
            }
        });
    }

    void funDiv(int inp) {
        fns.push_back([inp](long long curr) { return curr / inp; });
    }

    void funRep(int from, int to) {
        fns.push_back([from, to](long long curr) {
            string snum = to_string(curr);
            for (size_t i = 0; i < snum.size(); ++i) {
                if (snum[i] - '0' == from) {
                    snum[i] = '0' + to;
                }
            }

            return stoi(snum);
        });
    }

    void funOct() {
        fns.push_back([&](long long curr) {
            string oct = format("{:o}", curr);
            if (auto res = stoll(oct); !isExceedLimit(res)) {
                return res;
            } else {
                return curr;
            }
        });
    }

    void funBksp() {
        fns.push_back([](long long curr) { return curr / 10; });
    }

    int allPossible() {
        unordered_set<long long> nums;
        stack<int> stk;

        function<void(long long)> dfs = [&, this](long long curr) {
            stk.push(curr);

            while (!stk.empty()) {
                int node = stk.top();
                stk.pop();
                if (nums.count(node))
                    continue;
                nums.insert(node);
                for (size_t j = 0; j < fns.size(); ++j) {
                    auto nxt = fns[j](node);
                    if (nxt == node) {
                        continue;
                    }

                    stk.push(nxt);
                }
            }
        };
        dfs(0);

        return accumulate(nums.begin(), nums.end(), 0ll);
    }

  private:
    vector<function<long long(long long)>> fns;
    bool isExceedLimit(long long num) {
        int cnt = 0;
        while (num > 0) {
            ++cnt;
            num /= 10;
        }

        return cnt > LIMIT;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    FM fm;
    string tok;
    while (cin >> tok) {
        string b = tok.substr(1, tok.size() - 2); // strip the [ ]

        if (b == "oct") {
            fm.funOct();
        } else if (b == "bksp") {
            fm.funBksp();
        } else if (b[0] == '*') {
            fm.funMul(stoi(b.substr(1)));
        } else if (b[0] == '/') {
            fm.funDiv(stoi(b.substr(1)));
        } else if (auto arrow = b.find("->"); arrow != string::npos) {
            int from = stoi(b.substr(0, arrow));
            int to = stoi(b.substr(arrow + 2));
            fm.funRep(from, to);
        } else {
            fm.funAppend(stoi(b));
        }
    }

    int res = fm.allPossible();
    cout << "ans=" << res << endl;
    return 0;
}