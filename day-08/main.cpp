#include <bits/stdc++.h>
using namespace std;

constexpr long long PWS = 100000000000000;

class Pw {
  public:
    Pw(long long start, long long len, string&& seed)
        : start{PWS + start}, len{len}, seed{std::move(seed)} {
    }

    string get() {
        return pw;
    }

    void generate() {
        pw.clear();

        for (long long k = 0; k < len; ++k) {
            pw += charAt(start - 1 + k);
        }
    }

  private:
    // how many full steps fit in k letters
    // each step appends some characters to the end of the seed
    // step 1 appends 1, step 2 appends 2, ..., step n appends n
    // to have k letters added to the seed, it requires:
    // 1 + 2 + 3 + ... + n <= k
    // n(n+1)/2 <= k
    // n(n+1) <= 2*k
    // n^2 + n - 2k <= 0
    // n <= (-1 + sqrt(1 + 8k)) / 2
    long long stepsDone(long long k) {
        long long n = (sqrtl(8.0L * k + 1) - 1) / 2;
        return n;
    }

    // letter at 0-based index i
    char charAt(long long i) {
        const long long s = seed.size();
        while (i >= s) {
            long long k = i - s;               // offset past the seed
            long long step = stepsDone(k) + 1; // step that wrote index i

            // j = offset inside its block
            // j = k - (where N's block starts)
            // N's block starts right after the end of N-1th block
            // start = 1+2+...+(N-1) = ((N-1)*N)/2
            long long j = k - (step - 1) * step / 2;

            // step N copied indices N-1 .. 2N-2 in reverse, so offset j
            // came from index 2N-2-j
            i = 2 * step - 2 - j;
        }
        return seed[i];
    }

    long long start;
    long long len;
    string seed;
    string pw;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    string line;

    string seed;
    int start{0}, len{0};
    int idx = 0;
    while (getline(cin, line)) {
        if (idx == 0) {
            seed = line.substr(6);
        } else if (idx == 1) {
            start = stoi(line.substr(16));
        } else {
            len = stoi(line.substr(17));
        }
        ++idx;
    }

    Pw pw{start, len, std::move(seed)};
    pw.generate();
    auto res = pw.get();
    cout << "res=" << res << endl;

    return 0;
}