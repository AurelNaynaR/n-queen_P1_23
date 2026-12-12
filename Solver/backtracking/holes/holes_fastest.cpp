#include <cstdint>
#include <string>
#include <vector>

#include "nqueens.h"
std::vector<std::vector<int>> solveHoles(
    int n, const std::vector<std::string>& grid) {
  std::vector<std::vector<int>> solutions;

  if (static_cast<unsigned>(n - 1) > 11u) return solutions;
  if (static_cast<int>(grid.size()) < n) return solutions;

  int free_mask[12];
  bool mirror_sym = true;

  for (int r = 0; r < n; ++r) {
    if (static_cast<int>(grid[r].size()) < n) return solutions;
    int mask = 0;
    for (int c = 0; c < n; ++c) {
      if (grid[r][c] != 'H') mask |= (1 << c);
      if (c < n / 2 &&
          ((grid[r][c] == 'H') != (grid[r][n - 1 - c] == 'H'))) {
        mirror_sym = false;
      }
    }
    if (!mask) return solutions;
    free_mask[r] = mask;
  }

  static constexpr int max_sols[13] = {
      0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};

  uint64_t free_prod = 1, denom = 1;
  for (int r = 0; r < n; ++r) {
    free_prod *= static_cast<uint64_t>(__builtin_popcount(
        static_cast<unsigned>(free_mask[r])));
    denom *= static_cast<uint64_t>(n);
  }
  uint64_t est = (static_cast<uint64_t>(max_sols[n]) * free_prod +
                  denom - 1) / denom;
  if (est < 2) est = 2;
  if (est > static_cast<uint64_t>(max_sols[n]))
    est = static_cast<uint64_t>(max_sols[n]);
  solutions.reserve(static_cast<size_t>(est));

  int current[12];

  const int last_row = n - 1;
  const bool snap = snapshotsEnabled();
  unsigned sol_num = 0;

  int row0_mask = mirror_sym
      ? (free_mask[0] & ((1 << ((n + 1) / 2)) - 1))
      : free_mask[0];

  struct Frame { int cols, diag1, diag2, avail; };
  Frame stack[12];
  stack[0] = {0, 0, 0, row0_mask};
  int row = 0;

  while (row >= 0) {
    int avail = stack[row].avail;
    if (!avail) {
      --row;
      continue;
    }

    const int bit = avail & -avail;
    stack[row].avail = avail ^ bit;
    current[row] = __builtin_ctz(static_cast<unsigned>(bit));

    if (row == last_row) {
      solutions.emplace_back(current, current + n);
      if (snap)
        snapshot(nq::queensOf(solutions.back()),
                 "solution " + std::to_string(++sol_num));

      if (mirror_sym && current[0] < n / 2) {
        solutions.emplace_back(n);
        auto& mir = solutions.back();
        for (int r = 0; r < n; ++r) mir[r] = n - 1 - current[r];
        if (snap)
          snapshot(nq::queensOf(mir),
                   "solution " + std::to_string(++sol_num));
      }

      while (stack[row].avail) {
        const int nb = stack[row].avail & -stack[row].avail;
        stack[row].avail ^= nb;
        current[row] = __builtin_ctz(static_cast<unsigned>(nb));
        solutions.emplace_back(current, current + n);
        if (snap)
          snapshot(nq::queensOf(solutions.back()),
                   "solution " + std::to_string(++sol_num));
        if (mirror_sym && current[0] < n / 2) {
          solutions.emplace_back(n);
          auto& mir = solutions.back();
          for (int r = 0; r < n; ++r) mir[r] = n - 1 - current[r];
          if (snap)
            snapshot(nq::queensOf(mir),
                     "solution " + std::to_string(++sol_num));
        }
      }
      --row;
    } else {
      const int nr = row + 1;
      const int nc  = stack[row].cols  | bit;
      const int nd1 = (stack[row].diag1 | bit) << 1;
      const int nd2 = (stack[row].diag2 | bit) >> 1;
      const int na  = free_mask[nr] & ~(nc | nd1 | nd2);

      if (na) {
        stack[nr] = {nc, nd1, nd2, na};
        row = nr;
      }
    }
  }

  return solutions;
}
