#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "nqueens.h"

namespace {

void search(int row, int n, uint16_t all, uint16_t first_row_mask,
            bool use_symmetry, const int8_t* fixed_col, int* current,
            uint16_t columns, uint16_t diag_left, uint16_t diag_right,
            std::vector<std::vector<int>>* solutions, std::size_t& count,
            bool capture, unsigned& solution_number) {
  if (row == n) {
    ++count;
    if (solutions == nullptr) return;

    solutions->emplace_back(current, current + n);
    if (capture) {
      NQ_SNAPSHOT(nq::queensOf(solutions->back()),
                  "solution " + std::to_string(++solution_number));
    }

    if (use_symmetry && current[0] < n / 2) {
      solutions->emplace_back(n);
      std::vector<int>& mirrored = solutions->back();
      for (int r = 0; r < n; ++r) mirrored[r] = n - 1 - current[r];
      ++count;
      if (capture) {
        NQ_SNAPSHOT(nq::queensOf(mirrored),
                    "solution " + std::to_string(++solution_number));
      }
    }
    return;
  }

  uint16_t choices = static_cast<uint16_t>(
      all & ~(columns | diag_left | diag_right));
  if (fixed_col[row] >= 0) {
    choices &= static_cast<uint16_t>(1u << fixed_col[row]);
  } else if (row == 0 && use_symmetry) {
    choices &= first_row_mask;
  }

  while (choices != 0) {
    const uint16_t bit = static_cast<uint16_t>(choices & -choices);
    choices = static_cast<uint16_t>(choices & (choices - 1));

    int column = 0;
    for (uint16_t scan = bit; scan > 1; scan >>= 1) ++column;
    current[row] = column;

    search(row + 1, n, all, first_row_mask, use_symmetry, fixed_col,
           current, static_cast<uint16_t>(columns | bit),
           static_cast<uint16_t>(((diag_left | bit) << 1) & all),
           static_cast<uint16_t>((diag_right | bit) >> 1), solutions, count,
           capture, solution_number);
  }
}

}  

std::vector<std::vector<int>> solvePreplaced(
    int n, const std::vector<std::pair<int, int>>& preplaced) {
  std::vector<std::vector<int>> solutions;
  if (n < 1 || n > 12 || preplaced.size() > static_cast<std::size_t>(n)) {
    return solutions;
  }

  int8_t fixed_col[12];
  int current[12];
  for (int row = 0; row < n; ++row) {
    fixed_col[row] = -1;
    current[row] = -1;
  }

  uint16_t fixed_columns = 0;
  uint32_t fixed_diag_down = 0;
  uint32_t fixed_diag_up = 0;
  for (const auto& queen : preplaced) {
    const int row = queen.first;
    const int column = queen.second;
    if (static_cast<unsigned>(row) >= static_cast<unsigned>(n) ||
        static_cast<unsigned>(column) >= static_cast<unsigned>(n) ||
        fixed_col[row] >= 0) {
      return solutions;
    }

    const uint16_t column_bit = static_cast<uint16_t>(1u << column);
    const uint32_t diag_down = 1u << (row - column + n - 1);
    const uint32_t diag_up = 1u << (row + column);
    if ((fixed_columns & column_bit) || (fixed_diag_down & diag_down) ||
        (fixed_diag_up & diag_up)) {
      return solutions;
    }

    fixed_col[row] = static_cast<int8_t>(column);
    fixed_columns |= column_bit;
    fixed_diag_down |= diag_down;
    fixed_diag_up |= diag_up;
  }

  const uint16_t all = static_cast<uint16_t>((1u << n) - 1u);
  const bool use_symmetry = preplaced.empty();
  const uint16_t first_row_mask =
      static_cast<uint16_t>((1u << ((n + 1) / 2)) - 1u);

  std::size_t solution_count = 0;
  unsigned unused_number = 0;
  search(0, n, all, first_row_mask, use_symmetry, fixed_col, current, 0, 0,
         0, nullptr, solution_count, false, unused_number);

  solutions.reserve(solution_count);
  std::size_t written = 0;
  unsigned solution_number = 0;
  search(0, n, all, first_row_mask, use_symmetry, fixed_col, current, 0, 0,
         0, &solutions, written, snapshotsEnabled(), solution_number);
  return solutions;
}
