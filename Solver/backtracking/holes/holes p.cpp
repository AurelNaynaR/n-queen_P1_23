
#include <algorithm>
#include <string>
#include <vector>

#include "nqueens.h"

std::vector<std::vector<int>> solveHoles(
    int n, const std::vector<std::string>& grid) {

    std::vector<std::vector<int>> solutions;

    if (n < 1 || n > 12 ||
        static_cast<int>(grid.size()) < n) {
        return solutions;
    }

    for (int r = 0; r < n; ++r) {
        if (static_cast<int>(grid[r].size()) < n) {
            return solutions;
        }

        bool has_free_cell = false;

        for (int c = 0; c < n; ++c) {
            if (grid[r][c] != 'H') {
                has_free_cell = true;
                break;
            }
        }

        if (!has_free_cell) return solutions;
    }

    std::vector<int> permutation(n);

    for (int i = 0; i < n; ++i) {
        permutation[i] = i;
    }

    const bool capture = snapshotsEnabled();
    unsigned snapshot_no = 0;

    do {
        bool valid = true;
        bool diag1[23] = {};
        bool diag2[23] = {};

        for (int row = 0; row < n; ++row) {
            const int col = permutation[row];

            if (grid[row][col] == 'H') {
                valid = false;
                break;
            }

            const int d1 = row - col + n - 1;
            const int d2 = row + col;

            if (diag1[d1] || diag2[d2]) {
                valid = false;
                break;
            }

            diag1[d1] = true;
            diag2[d2] = true;
        }

        if (valid) {
            solutions.push_back(permutation);

            if (capture) {
                NQ_SNAPSHOT(
                    nq::queensOf(solutions.back()),
                    "solution " + std::to_string(++snapshot_no)
                );
            }
        }

    } while (std::next_permutation(
        permutation.begin(), permutation.end()
    ));

    return solutions;
}
