#include <cstdint>
#include <string>
#include <vector>

#include "nqueens.h"

namespace {

constexpr uint16_t kUpperBound[13] = {
    0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};

inline uint16_t lowestBit(uint16_t x) {
  return static_cast<uint16_t>(x & static_cast<uint16_t>(-x));
}

std::size_t countDfs(int row, int n, const uint16_t* freeMask,
                     bool symmetry, uint16_t cols, uint16_t left,
                     uint16_t right, bool firstLeft) {
  uint16_t choices = static_cast<uint16_t>(
      freeMask[row] & static_cast<uint16_t>(~(cols | left | right)));

  if (row == 0 && symmetry) {
    choices &= static_cast<uint16_t>((1u << ((n + 1) / 2)) - 1u);
  }

  std::size_t total = 0;
  while (choices) {
    const uint16_t bit = lowestBit(choices);
    choices = static_cast<uint16_t>(choices & (choices - 1));
    const bool mirror = row == 0 ? (__builtin_ctz(static_cast<unsigned>(bit)) < n / 2)
                                 : firstLeft;

    if (row == n - 1) {
      total += 1u + static_cast<unsigned>(symmetry && mirror);
    } else {
      total += countDfs(
          row + 1, n, freeMask, symmetry,
          static_cast<uint16_t>(cols | bit),
          static_cast<uint16_t>((left | bit) << 1),
          static_cast<uint16_t>((right | bit) >> 1), mirror);
    }
  }
  return total;
}

void emitSolutions(int n, const uint16_t* freeMask, bool symmetry,
                   std::vector<std::vector<int>>& out, bool capture) {
  uint16_t cols[12] = {};
  uint16_t left[12] = {};
  uint16_t right[12] = {};
  uint16_t available[12] = {};
  int current[12];

  const int last = n - 1;
  const uint16_t firstMask = symmetry
      ? static_cast<uint16_t>((1u << ((n + 1) / 2)) - 1u)
      : static_cast<uint16_t>((1u << n) - 1u);
  available[0] = static_cast<uint16_t>(freeMask[0] & firstMask);

  unsigned snapshotNo = 0;
  int row = 0;
  while (row >= 0) {
    uint16_t choices = available[row];
    if (!choices) {
      --row;
      continue;
    }

    const uint16_t bit = lowestBit(choices);
    available[row] = static_cast<uint16_t>(choices & (choices - 1));
    current[row] = __builtin_ctz(static_cast<unsigned>(bit));

    if (row == last) {
      do {
        out.emplace_back(current, current + n);
        if (capture) {
          NQ_SNAPSHOT(nq::queensOf(out.back()),
                      "solution " + std::to_string(++snapshotNo));
        }

        if (symmetry && current[0] < n / 2) {
          out.emplace_back(n);
          std::vector<int>& mirror = out.back();
          for (int r = 0; r < n; ++r) mirror[r] = n - 1 - current[r];
          if (capture) {
            NQ_SNAPSHOT(nq::queensOf(mirror),
                        "solution " + std::to_string(++snapshotNo));
          }
        }

        choices = available[row];
        if (!choices) break;
        const uint16_t next = lowestBit(choices);
        available[row] = static_cast<uint16_t>(choices & (choices - 1));
        current[row] = __builtin_ctz(static_cast<unsigned>(next));
      } while (true);

      --row;
      continue;
    }

    const int nextRow = row + 1;
    const uint16_t nextCols = static_cast<uint16_t>(cols[row] | bit);
    const uint16_t nextLeft = static_cast<uint16_t>((left[row] | bit) << 1);
    const uint16_t nextRight = static_cast<uint16_t>((right[row] | bit) >> 1);
    const uint16_t nextChoices = static_cast<uint16_t>(
        freeMask[nextRow] & static_cast<uint16_t>(~(nextCols | nextLeft | nextRight)));

    if (nextChoices) {
      cols[nextRow] = nextCols;
      left[nextRow] = nextLeft;
      right[nextRow] = nextRight;
      available[nextRow] = nextChoices;
      row = nextRow;
    }
  }
}

}  

std::vector<std::vector<int>> solveHoles(
    int n, const std::vector<std::string>& grid) {
  std::vector<std::vector<int>> solutions;
  if (n < 1 || n > 12 || static_cast<int>(grid.size()) < n) return solutions;

  uint16_t freeMask[12];
  bool symmetric = true;
  bool allFree = true;
  uint64_t allowedProduct = 1;
  uint64_t denominator = 1;

  for (int r = 0; r < n; ++r) {
    if (static_cast<int>(grid[r].size()) < n) return solutions;
    uint16_t mask = 0;
    for (int c = 0; c < n; ++c) {
      const bool hole = grid[r][c] == 'H';
      if (!hole) mask |= static_cast<uint16_t>(1u << c);
      else allFree = false;
      if (c < n / 2 && hole != (grid[r][n - 1 - c] == 'H')) symmetric = false;
    }
    if (!mask) return solutions;
    freeMask[r] = mask;
    allowedProduct *= static_cast<uint64_t>(__builtin_popcount(static_cast<unsigned>(mask)));
    denominator *= static_cast<uint64_t>(n);
  }

  std::size_t reserveCount = allFree
      ? kUpperBound[n]
      : static_cast<std::size_t>(
            (static_cast<uint64_t>(kUpperBound[n]) * allowedProduct + denominator / 2) /
            denominator);
  if (reserveCount > kUpperBound[n]) reserveCount = kUpperBound[n];

  if (!allFree && n == 12 && reserveCount >= 1024) {
    reserveCount = countDfs(0, n, freeMask, symmetric, 0, 0, 0, false);
  }

  if (reserveCount) solutions.reserve(reserveCount);
  emitSolutions(n, freeMask, symmetric, solutions, snapshotsEnabled());
  return solutions;
}
