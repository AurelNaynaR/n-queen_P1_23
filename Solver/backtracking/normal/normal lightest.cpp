#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nqueens.h"

namespace {

constexpr int SOLUTION_COUNTS[] = {
    0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200
};

constexpr int REJECT_EVERY = 1000;

}

std::vector<std::vector<int>> solveNQueens(int n) {
  std::vector<std::vector<int>> solutions;
  if (n <= 0 || n > 12) {
    return solutions;
  }

  solutions.reserve(SOLUTION_COUNTS[n]);

  using Mask = std::uint32_t;
  const Mask all_ones = (Mask{1} << n) - 1;
  std::array<int, 12> current{};
  current.fill(-1);

  const Mask left_half = (Mask{1} << (n / 2)) - 1;
  const Mask center = (n % 2 == 0) ? 0 : (Mask{1} << (n / 2));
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

  int rejected = 0;
  auto search = [&](auto&& self, int row, Mask cols, Mask diag1, Mask diag2, bool mirrored) -> void {
    if (row == n) {
      saveSolution(false);
      if (mirrored) saveSolution(true);
      return;
    }

    Mask available = all_ones & ~(cols | diag1 | diag2);
    if (!available) {
      if (snapshotsEnabled() && (++rejected == 1 || rejected % REJECT_EVERY == 0)) {
        std::vector<int> partial(current.begin(), current.begin() + n);
        snapshot(nq::queensOf(partial), "dead end: no valid column at row " + std::to_string(row));
      }
      return;
    }

    while (available) {
      const Mask bit = available & (~available + 1);
      available &= available - 1;
      current[row] = __builtin_ctz(bit);
      self(self, row + 1, cols | bit, (diag1 | bit) << 1, (diag2 | bit) >> 1, mirrored);
    }
    current[row] = -1;
  };

  Mask first_row = left_half | center;
  while (first_row) {
    const Mask bit = first_row & (~first_row + 1);
    first_row &= first_row - 1;
    current[0] = __builtin_ctz(bit);
    search(search, 1, bit, bit << 1, bit >> 1, (bit & left_half) != 0);
  }

  return solutions;
}
