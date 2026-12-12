#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nqueens.h"

namespace {

constexpr int SOLUTION_COUNTS[] = {
    0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200
};

const long long REJECT_EVERY = 1000;

}

std::vector<std::vector<int>> solveNQueens(int n) {
  std::vector<std::vector<int>> solutions;
  if (n <= 0 || n > 12) {
    return solutions;
  }

  solutions.reserve(SOLUTION_COUNTS[n]);

  if (n == 1) {
    solutions.push_back({0});
    NQ_SNAPSHOT(nq::queensOf(solutions.back()), "solution 1");
    return solutions;
  }

  const int all_ones = (1 << n) - 1;
  const int last_row = n - 1;

  int cols_mask[16];
  int diag1_mask[16];
  int diag2_mask[16];
  int avail_mask[16];
  std::array<int, 12> current{};

  const int left_half = (1 << (n / 2)) - 1;
  const int center = (n % 2 == 0) ? 0 : (1 << (n / 2));
  auto saveSolution = [&](bool mirrored) {
    if (mirrored) {
      solutions.emplace_back(n);
      std::vector<int>& solution = solutions.back();
      for (int row = 0; row < n; ++row) {
        solution[row] = n - 1 - current[row];
      }
    } else {
      solutions.emplace_back(current.begin(), current.begin() + n);
    }
    NQ_SNAPSHOT(nq::queensOf(solutions.back()),
                "solution " + std::to_string(solutions.size()));
  };

  int r = 0;
  cols_mask[0] = 0;
  diag1_mask[0] = 0;
  diag2_mask[0] = 0;
  avail_mask[0] = left_half | center;

  long long rejected = 0;

  while (r >= 0) {
    if (!avail_mask[r]) {
      current[r] = -1;
      --r;
      continue;
    }

    const int bit = avail_mask[r] & (-avail_mask[r]);
    avail_mask[r] &= (avail_mask[r] - 1);
    current[r] = __builtin_ctz(bit);

    if (r == last_row) {
      saveSolution(false);
      if (current[0] < n / 2) {
        saveSolution(true);
      }

      while (avail_mask[r]) {
        const int next_bit = avail_mask[r] & (-avail_mask[r]);
        avail_mask[r] &= (avail_mask[r] - 1);
        current[r] = __builtin_ctz(next_bit);
        saveSolution(false);
        if (current[0] < n / 2) {
          saveSolution(true);
        }
      }
      current[r] = -1;
      --r;
    } else {
      const int next_r = r + 1;
      const int next_cols = cols_mask[r] | bit;
      const int next_diag1 = (diag1_mask[r] | bit) << 1;
      const int next_diag2 = (diag2_mask[r] | bit) >> 1;
      const int next_avail = all_ones & ~(next_cols | next_diag1 | next_diag2);

      if (next_avail) {
        cols_mask[next_r] = next_cols;
        diag1_mask[next_r] = next_diag1;
        diag2_mask[next_r] = next_diag2;
        avail_mask[next_r] = next_avail;
        r = next_r;
      } else {
        if (snapshotsEnabled() && (++rejected == 1 || rejected % REJECT_EVERY == 0)) {
          std::vector<int> partial(current.begin(), current.begin() + n);
          snapshot(nq::queensOf(partial), "dead end: no valid column at row " + std::to_string(next_r));
        }
      }
    }
  }

  return solutions;
}
