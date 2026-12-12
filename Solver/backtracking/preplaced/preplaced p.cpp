
#include <algorithm>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "nqueens.h"

std::vector<std::vector<int>> solvePreplaced(
    int n,
    const std::vector<std::pair<int, int>>& preplaced) {

    std::vector<std::vector<int>> solutions;

    if (n < 1 || n > 12 ||
        preplaced.size() > static_cast<std::size_t>(n)) {
        return solutions;
    }

    std::vector<int> current(n, -1);
    std::vector<bool> used_columns(n, false);
    std::vector<int> free_rows;
    std::vector<int> free_columns;

    for (const auto& queen : preplaced) {
        const int row = queen.first;
        const int col = queen.second;

        if (row < 0 || row >= n || col < 0 || col >= n) {
            return solutions;
        }

        if (current[row] != -1 || used_columns[col]) {
            return solutions;
        }

        current[row] = col;
        used_columns[col] = true;
    }

    for (int row = 0; row < n; ++row) {
        if (current[row] == -1) {
            free_rows.push_back(row);
        }
    }

    for (int col = 0; col < n; ++col) {
        if (!used_columns[col]) {
            free_columns.push_back(col);
        }
    }

    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (current[i] == -1 || current[j] == -1) {
                continue;
            }

            if (std::abs(i - j) ==
                std::abs(current[i] - current[j])) {
                return solutions;
            }
        }
    }

    const bool capture = snapshotsEnabled();

    do {
        for (std::size_t i = 0; i < free_rows.size(); ++i) {
            current[free_rows[i]] = free_columns[i];
        }

        bool valid = true;

        for (int i = 0; i < n && valid; ++i) {
            for (int j = i + 1; j < n; ++j) {
                if (std::abs(i - j) ==
                    std::abs(current[i] - current[j])) {
                    valid = false;
                    break;
                }
            }
        }

        if (valid) {
            solutions.push_back(current);

            if (capture) {
                NQ_SNAPSHOT(
                    nq::queensOf(solutions.back()),
                    "solution " + std::to_string(solutions.size())
                );
            }
        }

    } while (std::next_permutation(
        free_columns.begin(), free_columns.end()
    ));

    return solutions;
}
