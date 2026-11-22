#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "nqueens.h"

namespace {

using Board = std::vector<std::pair<int, int>>;  // queens (baris, kolom)

struct Bitset144 {
  uint64_t w[3] = {0, 0, 0};

  inline void set(int i) { w[i >> 6] |= (1ULL << (i & 63)); }
  inline void reset(int i) { w[i >> 6] &= ~(1ULL << (i & 63)); }
  inline bool test(int i) const { return (w[i >> 6] >> (i & 63)) & 1ULL; }
  inline bool none() const { return (w[0] | w[1] | w[2]) == 0; }
  inline bool any() const { return (w[0] | w[1] | w[2]) != 0; }
  inline int count() const {
    return __builtin_popcountll(w[0]) + __builtin_popcountll(w[1]) + __builtin_popcountll(w[2]);
  }
  inline Bitset144 operator&(const Bitset144& o) const {
    return {w[0] & o.w[0], w[1] & o.w[1], w[2] & o.w[2]};
  }
  inline Bitset144 operator|(const Bitset144& o) const {
    return {w[0] | o.w[0], w[1] | o.w[1], w[2] | o.w[2]};
  }
  inline Bitset144 operator~() const {
    return {~w[0], ~w[1], ~w[2]};
  }
};

struct Cell {
  int r, c;
  int id;
};

class WalledBnB {
 public:
  WalledBnB(int n, const std::vector<std::string>& grid) : n_(n), grid_(grid) {
    if (n <= 0 || n > 12) return;

    for (int r = 0; r < n; ++r) {
      for (int c = 0; c < n; ++c) {
        if (grid[r][c] != 'W') {
          int id = static_cast<int>(cells_.size());
          cell_to_id_[r][c] = id;
          cells_.push_back({r, c, id});
        } else {
          cell_to_id_[r][c] = -1;
        }
      }
    }

    num_cells_ = static_cast<int>(cells_.size());
    if (num_cells_ == 0) return;

    conflicts_.assign(num_cells_, Bitset144{});
    for (int i = 0; i < num_cells_; ++i) {
      for (int j = 0; j < num_cells_; ++j) {
        if (i != j && attacks(cells_[i].r, cells_[i].c, cells_[j].r, cells_[j].c)) {
          conflicts_[i].set(j);
        }
      }
    }

    for (int r = 0; r < n; ++r) {
      int c = 0;
      while (c < n) {
        if (grid[r][c] == 'W') {
          ++c;
          continue;
        }
        std::vector<int> seg;
        while (c < n && grid[r][c] != 'W') {
          seg.push_back(cell_to_id_[r][c]);
          ++c;
        }
        if (!seg.empty()) {
          row_segments_.push_back(seg);
        }
      }
    }
    num_segments_ = static_cast<int>(row_segments_.size());

    segment_masks_.assign(num_segments_, Bitset144{});
    for (int s = 0; s < num_segments_; ++s) {
      for (int id : row_segments_[s]) {
        segment_masks_[s].set(id);
      }
    }
  }

  std::vector<Board> solve() {
    if (num_cells_ == 0) return {};

    best_size_ = 0;
    best_boards_.clear();
    current_queens_.reserve(num_segments_);

    greedy_lower_bound();

    Bitset144 forbidden{};
    search(0, forbidden);

    return std::move(best_boards_);
  }

 private:
  const int n_;
  const std::vector<std::string>& grid_;
  int cell_to_id_[16][16];
  std::vector<Cell> cells_;
  int num_cells_ = 0;
  std::vector<Bitset144> conflicts_;
  std::vector<std::vector<int>> row_segments_;
  std::vector<Bitset144> segment_masks_;
  int num_segments_ = 0;

  Board current_queens_;
  std::vector<Board> best_boards_;
  size_t best_size_ = 0;

  static int sign(int x) { return (x > 0) - (x < 0); }

  bool attacks(int r1, int c1, int r2, int c2) const {
    const bool sameLine = r1 == r2 || c1 == c2 || std::abs(r1 - r2) == std::abs(c1 - c2);
    if (!sameLine) return false;
    const int dr = sign(r2 - r1), dc = sign(c2 - c1);
    for (int r = r1 + dr, c = c1 + dc; r != r2 || c != c2; r += dr, c += dc) {
      if (grid_[r][c] == 'W') return false;
    }
    return true;
  }

  void greedy_lower_bound() {
    Bitset144 forbidden{};
    size_t count = 0;
    for (int s = 0; s < num_segments_; ++s) {
      int chosen = -1;
      int min_conflicts = 9999;
      for (int id : row_segments_[s]) {
        if (!forbidden.test(id)) {
          int conf = conflicts_[id].count();
          if (conf < min_conflicts) {
            min_conflicts = conf;
            chosen = id;
          }
        }
      }
      if (chosen != -1) {
        ++count;
        forbidden = forbidden | conflicts_[chosen];
        forbidden.set(chosen);
      }
    }
    best_size_ = count;
  }

  void search(int seg_idx, const Bitset144& forbidden) {
    if (current_queens_.size() + (num_segments_ - seg_idx) < best_size_) {
      return;
    }

    if (seg_idx == num_segments_) {
      if (current_queens_.size() > best_size_) {
        best_size_ = current_queens_.size();
        best_boards_.clear();
        best_boards_.push_back(current_queens_);
        NQ_SNAPSHOT(current_queens_, "new record: " + std::to_string(best_size_) + " queens");
      } else if (current_queens_.size() == best_size_ && best_size_ > 0) {
        best_boards_.push_back(current_queens_);
        NQ_SNAPSHOT(current_queens_, "another board with " + std::to_string(best_size_) + " queens");
      }
      return;
    }

    int possible_future_queens = 0;
    const Bitset144 avail = ~forbidden;
    for (int s = seg_idx; s < num_segments_; ++s) {
      if ((segment_masks_[s] & avail).any()) {
        ++possible_future_queens;
      }
    }

    if (current_queens_.size() + possible_future_queens < best_size_) {
      return;
    }

    const auto& seg = row_segments_[seg_idx];
    for (int cell_id : seg) {
      if (!forbidden.test(cell_id)) {
        current_queens_.emplace_back(cells_[cell_id].r, cells_[cell_id].c);
        Bitset144 next_forbidden = forbidden | conflicts_[cell_id];
        next_forbidden.set(cell_id);

        search(seg_idx + 1, next_forbidden);

        current_queens_.pop_back();
      }
    }

    search(seg_idx + 1, forbidden);
  }
};

}  // namespace

std::vector<std::vector<std::pair<int, int>>> solveWalled(int n, const std::vector<std::string>& grid) {
  return WalledBnB(n, grid).solve();
}
