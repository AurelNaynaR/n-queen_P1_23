#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "nqueens.h"

namespace {

using Board = std::vector<std::pair<int, int>>;

struct Bitset144 {
  uint64_t words[3] = {0, 0, 0};

  void set(int bit) { words[bit >> 6] |= uint64_t{1} << (bit & 63); }
  bool test(int bit) const { return (words[bit >> 6] >> (bit & 63)) & 1U; }

  Bitset144& operator|=(const Bitset144& other) {
    words[0] |= other.words[0];
    words[1] |= other.words[1];
    words[2] |= other.words[2];
    return *this;
  }
};

struct Segment {
  std::array<uint8_t, 12> cells{};
  uint8_t size = 0;
};

struct SegmentSet {
  uint64_t words[2] = {0, 0};

  bool test(int bit) const { return (words[bit >> 6] >> (bit & 63)) & 1U; }
  void set(int bit) { words[bit >> 6] |= uint64_t{1} << (bit & 63); }
};

class WalledBnB {
 public:
  WalledBnB(int n, const std::vector<std::string>& grid) : n_(n), grid_(grid) {
    if (n_ <= 0 || n_ > 12 || static_cast<int>(grid_.size()) < n_) return;
    for (int row = 0; row < n_; ++row) {
      if (static_cast<int>(grid_[row].size()) < n_) return;
    }

    valid_ = true;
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
    search({}, {});
    return std::move(best_boards_);
  }

 private:
  static constexpr int kBoardSize = 12;
  static constexpr int kMaxCells = 144;
  static constexpr int kMaxSegments = kBoardSize * ((kBoardSize + 1) / 2);

  const int n_;
  const std::vector<std::string>& grid_;
  bool valid_ = false;
  bool no_walls_ = true;
  int free_cells_ = 0;
  std::array<Segment, kMaxSegments> segments_{};
  int segment_count_ = 0;
  std::array<Bitset144, kMaxCells> conflicts_{};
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
        while (col < n_ && grid_[row][col] != 'W') {
          segment.cells[segment.size++] = static_cast<uint8_t>(row * n_ + col);
          ++free_cells_;
          ++col;
        }
      }
    }
  }

  void buildConflicts() {
    constexpr int dr[4] = {0, 1, 1, 1};
    constexpr int dc[4] = {1, 0, 1, -1};

    for (int row = 0; row < n_; ++row) {
      for (int col = 0; col < n_; ++col) {
        if (grid_[row][col] == 'W') continue;
        const int from = row * n_ + col;

        for (int direction = 0; direction < 4; ++direction) {
          int r = row + dr[direction];
          int c = col + dc[direction];
          while (r >= 0 && r < n_ && c >= 0 && c < n_ && grid_[r][c] != 'W') {
            const int to = r * n_ + c;
            conflicts_[from].set(to);
            conflicts_[to].set(from);
            r += dr[direction];
            c += dc[direction];
          }
        }
      }
    }
  }

  int conflictDegree(int cell) const {
    return __builtin_popcountll(conflicts_[cell].words[0]) +
           __builtin_popcountll(conflicts_[cell].words[1]) +
           __builtin_popcountll(conflicts_[cell].words[2]);
  }

  void seedLowerBound() {
    std::array<int, kMaxSegments> order{};
    for (int i = 0; i < segment_count_; ++i) order[i] = i;

    for (int strategy = 0; strategy < 4; ++strategy) {
      if (strategy == 1) {
        std::reverse(order.begin(), order.begin() + segment_count_);
      } else if (strategy == 2) {
        std::sort(order.begin(), order.begin() + segment_count_, [this](int a, int b) {
          return segments_[a].size < segments_[b].size;
        });
      } else if (strategy == 3) {
        std::sort(order.begin(), order.begin() + segment_count_, [this](int a, int b) {
          return segments_[a].size > segments_[b].size;
        });
      }

      Bitset144 forbidden;
      int count = 0;
      for (int i = 0; i < segment_count_; ++i) {
        const Segment& segment = segments_[order[i]];
        int chosen = -1;
        int min_degree = kMaxCells + 1;
        for (int j = 0; j < segment.size; ++j) {
          const int cell = segment.cells[j];
          if (forbidden.test(cell)) continue;
          const int degree = conflictDegree(cell);
          if (degree < min_degree) {
            min_degree = degree;
            chosen = cell;
          }
        }
        if (chosen >= 0) {
          ++count;
          forbidden |= conflicts_[chosen];
          forbidden.set(chosen);
        }
      }
      best_size_ = std::max(best_size_, static_cast<size_t>(count));
    }
  }

  void saveCurrent(bool mirrored = false) {
    if (static_cast<size_t>(current_size_) < best_size_) return;

    Board board;
    board.reserve(static_cast<size_t>(current_size_));
    for (int i = 0; i < current_size_; ++i) {
      const int cell = current_[i];
      const int row = cell / n_;
      const int col = cell % n_;
      board.emplace_back(row, mirrored ? n_ - 1 - col : col);
    }

    if (board.size() > best_size_) {
      best_size_ = board.size();
      best_boards_.clear();
      best_boards_.push_back(std::move(board));
      NQ_SNAPSHOT(best_boards_.back(), "new record: " + std::to_string(best_size_) + " queens");
    } else if (board.size() == best_size_) {
      best_boards_.push_back(std::move(board));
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

    const int all = (1 << n_) - 1;
    int available = all & ~(cols | diag_left | diag_right);
    if (row == 0) available &= roots;

    while (available) {
      const int bit = available & -available;
      available &= available - 1;
      const int col = __builtin_ctz(static_cast<unsigned>(bit));
      current_[current_size_++] = static_cast<uint8_t>(row * n_ + col);
      enumerateUnwalled(row + 1, cols | bit, ((diag_left | bit) << 1) & all,
                        (diag_right | bit) >> 1, row == 0 ? col : root_col, roots);
      --current_size_;
    }
  }

  void search(const Bitset144& forbidden, SegmentSet processed) {
    int selected_segment = -1;
    int selected_count = kMaxCells + 1;
    int selected_score = -1;
    int possible_segments = 0;

    for (int s = 0; s < segment_count_; ++s) {
      if (processed.test(s)) continue;

      const Segment& segment = segments_[s];
      int count = 0;
      int score = 0;
      for (int i = 0; i < segment.size; ++i) {
        const int cell = segment.cells[i];
        if (forbidden.test(cell)) continue;
        ++count;
        score += conflictDegree(cell);
      }

      if (count == 0) {
        processed.set(s);
        continue;
      }

      ++possible_segments;
      if (count < selected_count || (count == selected_count && score > selected_score)) {
        selected_segment = s;
        selected_count = count;
        selected_score = score;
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
    for (int i = 0; i < segment.size; ++i) {
      const int cell = segment.cells[i];
      if (!forbidden.test(cell)) choices[choice_count++] = static_cast<uint8_t>(cell);
    }
    std::sort(choices.begin(), choices.begin() + choice_count, [this](int a, int b) {
      return conflictDegree(a) < conflictDegree(b);
    });

    SegmentSet next_processed = processed;
    next_processed.set(selected_segment);
    for (int i = 0; i < choice_count; ++i) {
      const int cell = choices[i];
      current_[current_size_++] = cell;
      Bitset144 next_forbidden = forbidden;
      next_forbidden |= conflicts_[cell];
      next_forbidden.set(cell);
      search(next_forbidden, next_processed);
      --current_size_;
    }

    if (current_size_ + possible_segments > static_cast<int>(best_size_)) {
      search(forbidden, next_processed);
    }
  }
};

}  

std::vector<std::vector<std::pair<int, int>>> solveWalled(
    int n, const std::vector<std::string>& grid) {
  return WalledBnB(n, grid).solve();
}
