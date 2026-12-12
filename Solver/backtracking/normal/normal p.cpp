
#include <algorithm>
#include <array>
#include <string>
#include <vector>

#include "nqueens.h"

std::vector<std::vector<int>> solveNQueens(int n) {
    std::vector<std::vector<int>> solutions;

    if (n <= 0 || n > 12) {
        return solutions;
    }

    std::array<int, 12> permutation{};

    for (int i = 0; i < n; ++i) {
        permutation[i] = i;
    }

    do {
        std::array<bool, 23> diag1{};
        std::array<bool, 23> diag2{};

        bool valid = true;

        for (int row = 0; row < n; ++row) {
            const int col = permutation[row];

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
            solutions.emplace_back(
                permutation.begin(),
                permutation.begin() + n
            );

            NQ_SNAPSHOT(
                nq::queensOf(solutions.back()),
                "solution " + std::to_string(solutions.size())
            );
        }

    } while (std::next_permutation(
        permutation.begin(),
        permutation.begin() + n
    ));

    return solutions;
}
