#include <cstdint>
#include <string>
#include <vector>
#include "nqueens.h"

std::vector<std::vector<int>> solvePreplaced(
    int n, const std::vector<std::pair<int, int>>& preplaced) {
  std::vector<std::vector<int>> solutions;
  if (n < 1 || n > 12 || preplaced.size() > static_cast<size_t>(n)) {
    return solutions;
  }

  int8_t fixed_col[12];
  for (int r = 0; r < n; ++r) fixed_col[r] = -1;

  uint16_t fixed_cols = 0;
  uint32_t fixed_d1 = 0;
  uint32_t fixed_d2 = 0;
  int8_t fixed_sum[12];
  int8_t fixed_diff[12];
  const uint8_t pcount = static_cast<uint8_t>(preplaced.size());

  for (uint8_t i = 0; i < pcount; ++i) {
    const int r = preplaced[i].first;
    const int c = preplaced[i].second;

    if (static_cast<unsigned>(r) >= static_cast<unsigned>(n) ||
        static_cast<unsigned>(c) >= static_cast<unsigned>(n) ||
        fixed_col[r] >= 0) {
      return solutions;
    }

    const uint16_t cb = static_cast<uint16_t>(1u << c);
    const uint32_t d1b = 1u << (r - c + n - 1);
    const uint32_t d2b = 1u << (r + c);

    if ((fixed_cols & cb) || (fixed_d1 & d1b) || (fixed_d2 & d2b)) {
      return solutions;
    }

    fixed_col[r] = static_cast<int8_t>(c);
    fixed_cols = static_cast<uint16_t>(fixed_cols | cb);
    fixed_d1 |= d1b;
    fixed_d2 |= d2b;
    fixed_sum[i] = static_cast<int8_t>(r + c);
    fixed_diff[i] = static_cast<int8_t>(r - c);
  }

  int current[12];
  uint8_t free_rows[12];
  uint8_t free_count = 0;

  for (int r = 0; r < n; ++r) {
    current[r] = fixed_col[r];
    if (fixed_col[r] < 0) {
      free_rows[free_count++] = static_cast<uint8_t>(r);
    }
  }

  const bool capture = snapshotsEnabled();

  if (free_count == 0) {
    solutions.emplace_back(current, current + n);
    if (capture) snapshot(nq::queensOf(solutions.back()), "solution 1");
    return solutions;
  }

  const uint16_t full = static_cast<uint16_t>((1u << n) - 1u);
  uint16_t row_valid[12];

  for (uint8_t i = 0; i < free_count; ++i) {
    const int r = free_rows[i];
    uint16_t forbidden = fixed_cols;

    for (uint8_t k = 0; k < pcount; ++k) {
      const int c1 = r - fixed_diff[k];
      const int c2 = fixed_sum[k] - r;

      if (static_cast<unsigned>(c1) < static_cast<unsigned>(n)) {
        forbidden = static_cast<uint16_t>(forbidden | (1u << c1));
      }
      if (static_cast<unsigned>(c2) < static_cast<unsigned>(n)) {
        forbidden = static_cast<uint16_t>(forbidden | (1u << c2));
      }
    }

    row_valid[i] = static_cast<uint16_t>(full & ~forbidden);
    if (row_valid[i] == 0) return solutions;
  }

  if (free_count == 1) {
    uint16_t choices = row_valid[0];
    if (pcount != 0) {
      solutions.reserve(static_cast<size_t>(
          __builtin_popcount(static_cast<unsigned>(choices))));
    }

    do {
      const uint16_t bit = static_cast<uint16_t>(choices & -choices);
      choices = static_cast<uint16_t>(choices & (choices - 1u));
      current[free_rows[0]] = __builtin_ctz(static_cast<unsigned>(bit));
      solutions.emplace_back(current, current + n);
      if (capture) {
        snapshot(nq::queensOf(solutions.back()),
                 "solution " + std::to_string(solutions.size()));
      }
    } while (choices);
    return solutions;
  }

  uint8_t delta[11];
  for (uint8_t i = 0; i + 1 < free_count; ++i) {
    delta[i] = static_cast<uint8_t>(free_rows[i + 1] - free_rows[i]);
  }

  uint16_t cols[12] = {};
  uint16_t diag_l[12] = {};
  uint16_t diag_r[12] = {};
  uint16_t avail[12];
  avail[0] = row_valid[0];

  int idx = 0;
  const int last = static_cast<int>(free_count) - 1;

  while (idx >= 0) {
    uint16_t choices = avail[idx];

    if (choices == 0) {
      if (capture) current[free_rows[idx]] = -1;
      --idx;
      continue;
    }

    const uint16_t bit = static_cast<uint16_t>(choices & -choices);
    avail[idx] = static_cast<uint16_t>(choices & (choices - 1u));
    current[free_rows[idx]] = __builtin_ctz(static_cast<unsigned>(bit));

    if (idx == last) {
      do {
        solutions.emplace_back(current, current + n);
        if (capture) {
          snapshot(nq::queensOf(solutions.back()),
                   "solution " + std::to_string(solutions.size()));
        }

        choices = avail[idx];
        if (choices == 0) break;

        const uint16_t next_bit = static_cast<uint16_t>(choices & -choices);
        avail[idx] = static_cast<uint16_t>(choices & (choices - 1u));
        current[free_rows[idx]] =
            __builtin_ctz(static_cast<unsigned>(next_bit));
      } while (true);

      if (capture) current[free_rows[idx]] = -1;
      --idx;
      continue;
    }

    const int next = idx + 1;
    const uint16_t next_cols =
        static_cast<uint16_t>(cols[idx] | bit);
    const uint16_t next_dl =
        static_cast<uint16_t>((diag_l[idx] | bit) << delta[idx]);
    const uint16_t next_dr =
        static_cast<uint16_t>((diag_r[idx] | bit) >> delta[idx]);
    const uint16_t next_avail =
        static_cast<uint16_t>(row_valid[next] &
                              ~(next_cols | next_dl | next_dr));

    if (next_avail) {
      cols[next] = next_cols;
      diag_l[next] = next_dl;
      diag_r[next] = next_dr;
      avail[next] = next_avail;
      idx = next;
    }
  }

  return solutions;
}