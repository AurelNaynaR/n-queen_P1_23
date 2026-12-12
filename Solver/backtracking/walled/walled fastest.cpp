#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "nqueens.h"

namespace {

using Board = std::vector<std::pair<int, int>>;

int bitCount(uint16_t bits) {
  return __builtin_popcount(static_cast<unsigned>(bits));
}

int bitIndex(uint64_t bit) {
  return __builtin_ctzll(bit);
}

int columnIndex(uint16_t bit) {
  return __builtin_ctz(static_cast<unsigned>(bit));
}

struct Segment {
  uint16_t columns = 0;
  uint8_t row = 0;
  uint8_t size = 0;
};

struct SegmentSet {
  uint64_t words[2] = {0, 0};

  void set(int bit) { words[bit >> 6] |= uint64_t{1} << (bit & 63); }
  void clear(int bit) { words[bit >> 6] &= ~(uint64_t{1} << (bit & 63)); }
};

class WalledBnB {
 public:
  enum {
    kBoardSize = 12,
    kMaxCells = 144,
    kMaxSegments = kBoardSize * ((kBoardSize + 1) / 2)
  };

  WalledBnB(int n, const std::vector<std::string>& grid) : n_(n), grid_(grid) {
    if (n_ <= 0 || n_ > 12 || static_cast<int>(grid_.size()) < n_) return;
    for (int row = 0; row < n_; ++row) {
      if (static_cast<int>(grid_[row].size()) < n_) return;
    }

    valid_ = true;
    all_columns_ = (1 << n_) - 1;
    buildSegments();
    if (!no_walls_ || n_ < 4) buildConflicts();
  }

  std::vector<Board> solve() {
    if (!valid_) return {};
    if (free_cells_ == 0) {
      best_boards_.emplace_back();
      NQ_SNAPSHOT(best_boards_.back(), "new record: 0 queens");
      return std::move(best_boards_);
    }

    if (no_walls_ && n_ >= 4) {
      best_size_ = static_cast<size_t>(n_);
      const int half = n_ / 2;
      const int left_roots = (1 << half) - 1;
      const int center_root = (n_ % 2 == 0) ? 0 : (1 << half);
      const int roots = left_roots | center_root;
      enumerateUnwalled(0, 0, 0, 0, -1, roots);
      return std::move(best_boards_);
    }

    seedLowerBound();
    SegmentSet remaining;
    for (int s = 0; s < segment_count_; ++s) remaining.set(s);
    std::array<uint16_t, kBoardSize> forbidden{};
    search(forbidden, remaining);
    return std::move(best_boards_);
  }

 private:
  const int n_;
  const std::vector<std::string>& grid_;
  bool valid_ = false;
  bool no_walls_ = true;
  int all_columns_ = 0;
  int free_cells_ = 0;
  std::array<Segment, kMaxSegments> segments_{};
  int segment_count_ = 0;
  std::array<uint16_t, kMaxCells * kBoardSize> conflicts_{};
  std::array<uint8_t, kMaxCells> conflict_degrees_{};
  std::array<uint8_t, kMaxSegments> current_{};
  int current_size_ = 0;
  std::vector<Board> best_boards_;
  size_t best_size_ = 0;

  void buildSegments() {
    for (int row = 0; row < n_; ++row) {
      int col = 0;
      while (col < n_) {
        if (grid_[row][col] == 'W') {
          no_walls_ = false;
          ++col;
          continue;
        }

        Segment& segment = segments_[segment_count_++];
        segment.row = static_cast<uint8_t>(row);
        while (col < n_ && grid_[row][col] != 'W') {
          segment.columns |= static_cast<uint16_t>(1U << col);
          ++segment.size;
          ++free_cells_;
          ++col;
        }
      }
    }
  }

  void buildConflicts() {
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};
    for (int row = 0; row < n_; ++row) {
      for (int col = 0; col < n_; ++col) {
        if (grid_[row][col] == 'W') continue;
        const int from = row * n_ + col;
        for (int direction = 0; direction < 4; ++direction) {
          int r = row + dr[direction];
          int c = col + dc[direction];
          while (r >= 0 && r < n_ && c >= 0 && c < n_ && grid_[r][c] != 'W') {
            conflicts_[from * n_ + r] |= static_cast<uint16_t>(1U << c);
            conflicts_[(r * n_ + c) * n_ + row] |= static_cast<uint16_t>(1U << col);
            r += dr[direction];
            c += dc[direction];
          }
        }
      }
    }
    for (int cell = 0; cell < n_ * n_; ++cell) {
      if (grid_[cell / n_][cell % n_] == 'W') continue;
      int degree = 0;
      for (int row = 0; row < n_; ++row) {
        degree += bitCount(conflicts_[cell * n_ + row]);
      }
      conflict_degrees_[cell] = static_cast<uint8_t>(degree);
    }
  }

  int conflictDegree(int cell) const { return conflict_degrees_[cell]; }

  void seedLowerBound() {
    std::array<uint8_t, kMaxSegments> order{};
    for (int i = 0; i < segment_count_; ++i) {
      order[i] = static_cast<uint8_t>(i);
    }
    for (int strategy = 0; strategy < 2; ++strategy) {
      if (strategy == 1) {
        std::reverse(order.begin(), order.begin() + segment_count_);
      }

      std::array<uint16_t, kBoardSize> forbidden{};
      int count = 0;
      for (int i = 0; i < segment_count_; ++i) {
        const Segment& segment = segments_[order[i]];
        int chosen = -1;
        int min_degree = kMaxCells + 1;
        uint16_t choices = segment.columns & static_cast<uint16_t>(~forbidden[segment.row]);
        while (choices) {
          const uint16_t bit = static_cast<uint16_t>(choices & -choices);
          choices &= static_cast<uint16_t>(choices - 1);
          const int col = columnIndex(bit);
          const int cell = segment.row * n_ + col;
          const int degree = conflictDegree(cell);
          if (degree < min_degree) {
            min_degree = degree;
            chosen = cell;
          }
        }
        if (chosen >= 0) {
          ++count;
          for (int row = 0; row < n_; ++row) {
            forbidden[row] |= conflicts_[chosen * n_ + row];
          }
          forbidden[chosen / n_] |= static_cast<uint16_t>(1U << (chosen % n_));
        }
      }
      best_size_ = std::max(best_size_, static_cast<size_t>(count));
    }
  }

  void saveCurrent(bool mirrored = false) {
    if (static_cast<size_t>(current_size_) < best_size_) return;

    const bool new_record = static_cast<size_t>(current_size_) > best_size_;
    if (new_record) {
      best_boards_.clear();
      best_size_ = static_cast<size_t>(current_size_);
    }

    best_boards_.emplace_back();
    Board& board = best_boards_.back();
    board.reserve(static_cast<size_t>(current_size_));
    for (int i = 0; i < current_size_; ++i) {
      const int cell = current_[i];
      const int row = cell / n_;
      const int col = cell % n_;
      board.emplace_back(row, mirrored ? n_ - 1 - col : col);
    }

    if (new_record) {
      NQ_SNAPSHOT(best_boards_.back(), "new record: " + std::to_string(best_size_) + " queens");
    } else {
      NQ_SNAPSHOT(best_boards_.back(), "another board with " + std::to_string(best_size_) + " queens");
    }
  }

  void enumerateUnwalled(int row, int cols, int diag_left, int diag_right,
                         int root_col, int roots) {
    if (row == n_) {
      saveCurrent();
      if (root_col < n_ / 2) saveCurrent(true);
      return;
    }

    int available = all_columns_ & ~(cols | diag_left | diag_right);
    if (row == 0) available &= roots;

    while (available) {
      const int bit = available & -available;
      available &= available - 1;
      const int col = bitIndex(bit);
      current_[current_size_++] = static_cast<uint8_t>(row * n_ + col);
      enumerateUnwalled(row + 1, cols | bit, ((diag_left | bit) << 1) & all_columns_,
                        (diag_right | bit) >> 1, row == 0 ? col : root_col, roots);
      --current_size_;
    }
  }

  void search(std::array<uint16_t, kBoardSize>& forbidden, SegmentSet remaining) {
    int selected_segment = -1;
    uint64_t selected_bit = 0;
    int selected_word = 0;
    int selected_count = kMaxCells + 1;
    int possible_segments = 0;

    for (int word = 0; word < 2; ++word) {
      uint64_t pending = remaining.words[word];
      while (pending) {
        const uint64_t bit = pending & -pending;
        pending &= pending - 1;
        const int s = word * 64 + bitIndex(bit);
        const Segment& segment = segments_[s];
        const uint16_t choices =
            segment.columns & static_cast<uint16_t>(~forbidden[segment.row]);
        const int count = bitCount(choices);

        if (count == 0) {
          remaining.clear(s);
          continue;
        }

        ++possible_segments;
        if (count < selected_count) {
          selected_segment = s;
          selected_bit = bit;
          selected_word = word;
          selected_count = count;
          continue;
        }
      }
    }

    if (current_size_ + possible_segments < static_cast<int>(best_size_)) return;
    if (selected_segment < 0) {
      saveCurrent();
      return;
    }

    const Segment& segment = segments_[selected_segment];
    std::array<uint8_t, 12> choices{};
    int choice_count = 0;
    uint16_t available_choices =
        segment.columns & static_cast<uint16_t>(~forbidden[segment.row]);
    while (available_choices) {
      const uint16_t bit = static_cast<uint16_t>(available_choices & -available_choices);
      available_choices &= static_cast<uint16_t>(available_choices - 1);
      choices[choice_count++] = static_cast<uint8_t>(segment.row * n_ + columnIndex(bit));
    }
    for (int i = 1; i < choice_count; ++i) {
      const uint8_t cell = choices[i];
      const int degree = conflictDegree(cell);
      int j = i;
      while (j > 0 && conflictDegree(choices[j - 1]) < degree) {
        choices[j] = choices[j - 1];
        --j;
      }
      choices[j] = cell;
    }

    SegmentSet next_remaining = remaining;
    next_remaining.words[selected_word] &= ~selected_bit;
    for (int i = 0; i < choice_count; ++i) {
      const int cell = choices[i];
      current_[current_size_++] = cell;
      std::array<uint16_t, kBoardSize> added_forbidden{};
      for (int row = 0; row < n_; ++row) {
        added_forbidden[row] =
            conflicts_[cell * n_ + row] & static_cast<uint16_t>(~forbidden[row]);
        forbidden[row] |= added_forbidden[row];
      }
      const int queen_row = cell / n_;
      const uint16_t queen_bit = static_cast<uint16_t>(1U << (cell % n_));
      added_forbidden[queen_row] |= queen_bit & static_cast<uint16_t>(~forbidden[queen_row]);
      forbidden[queen_row] |= queen_bit;
      search(forbidden, next_remaining);
      for (int row = 0; row < n_; ++row) {
        forbidden[row] &= static_cast<uint16_t>(~added_forbidden[row]);
      }
      --current_size_;
    }

    if (current_size_ + possible_segments > static_cast<int>(best_size_)) {
      search(forbidden, next_remaining);
    }
  }
};

}

std::vector<std::vector<std::pair<int, int>>> solveWalled(
    int n, const std::vector<std::string>& grid) {
  return WalledBnB(n, grid).solve();
}
