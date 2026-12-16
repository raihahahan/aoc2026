#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<string> grid;
    string x;
    while (cin >> x) {
        cout << x << endl;
        grid.push_back(x);
        x.clear();
    }

    const int ROWS = grid.size(), COLS = grid[0].size();

    auto check = [&](int row, int col) {
        int res = 0;
        for (int r = row; r < ROWS; ++r) {
            for (int c = col + 1; c < COLS; ++c) {
                if (grid[r][c] == '#') {
                    int dr = r - row;
                    int dc = c - col;

                    // bottom left
                    int r1 = row + dc;
                    int c1 = col - dr;

                    // cout << "tl:" << row << "," << col << endl;
                    // cout << "tr:" << r << "," << c << endl;
                    // cout << "bl:" << r1 << "," << c1 << endl;
                    // cout << "br:" << (r1 + dr) << "," << (c1 + dc) << endl;
                    // cout << "========\n";

                    if (r1 >= ROWS || c1 < 0) {
                        continue;
                    }

                    if (grid[r1][c1] != '#') {
                        continue;
                    }

                    // bottom right
                    int r2 = r1 + dr;
                    int c2 = c1 + dc;

                    if (r2 >= ROWS || c2 >= COLS) {
                        continue;
                    }

                    if (grid[r2][c2] != '#') {
                        continue;
                    }

                    ++res;
                }
            }
        };

        return res;
    };

    int res = 0;
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (grid[r][c] == '#') {
                res += check(r, c);
            }
        }
    }

    cout << "res=" << res << endl;
    return 0;
}