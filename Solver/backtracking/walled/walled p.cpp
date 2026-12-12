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

    void set(int bit) {
        words[bit >> 6] |= uint64_t{1} << (bit & 63);
    }

    bool test(int bit) const {
        return (words[bit >> 6] >> (bit & 63)) & 1ULL;
    }
};

class WalledMaximumIndependentSet {
public:
    static constexpr int kMaxN = 12;
    static constexpr int kMaxCells = kMaxN * kMaxN;

    WalledMaximumIndependentSet(
        int n, const std::vector<std::string>& grid
    ) : n_(n), grid_(grid) {
        if (n_ <= 0 || n_ > kMaxN ||
            static_cast<int>(grid_.size()) < n_) {
            return;
        }

        for (int r = 0; r < n_; ++r) {
            if (static_cast<int>(grid_[r].size()) < n_) {
                return;
            }
        }

        valid_ = true;
        buildConflictGraph();
    }

    std::vector<Board> solve() {
        if (!valid_) return {};

        std::vector<int> candidates;
        candidates.reserve(vertex_count_);

        for (int cell = 0; cell < n_ * n_; ++cell) {
            if (grid_[cell / n_][cell % n_] != 'W') {
                candidates.push_back(cell);
            }
        }

        search(candidates);
        return std::move(best_boards_);
    }

private:
    const int n_;
    const std::vector<std::string>& grid_;
    bool valid_ = false;

    std::array<Bitset144, kMaxCells> adjacent_{};
    int vertex_count_ = 0;

    std::array<int, kMaxCells> current_{};
    int current_size_ = 0;

    int best_size_ = -1;
    std::vector<Board> best_boards_;

    void addConflictEdge(int a, int b) {
        adjacent_[a].set(b);
        adjacent_[b].set(a);
    }

    void buildConflictGraph() {
        const int dr[4] = {0, 1, 1, 1};
        const int dc[4] = {1, 0, 1, -1};

        for (int r = 0; r < n_; ++r) {
            for (int c = 0; c < n_; ++c) {
                if (grid_[r][c] == 'W') continue;

                ++vertex_count_;
                const int from = r * n_ + c;

                for (int d = 0; d < 4; ++d) {
                    int nr = r + dr[d];
                    int nc = c + dc[d];

                    while (nr >= 0 && nr < n_ &&
                           nc >= 0 && nc < n_ &&
                           grid_[nr][nc] != 'W') {
                        addConflictEdge(from, nr * n_ + nc);
                        nr += dr[d];
                        nc += dc[d];
                    }
                }
            }
        }
    }

    bool areAdjacent(int a, int b) const {
        return adjacent_[a].test(b);
    }

    int cliqueCoverUpperBound(
        const std::vector<int>& candidates
    ) const {
        std::vector<std::vector<int>> cliques;
        cliques.reserve(candidates.size());

        for (int v : candidates) {
            bool inserted = false;

            for (auto& clique : cliques) {
                bool fits = true;

                for (int u : clique) {
                    if (!areAdjacent(v, u)) {
                        fits = false;
                        break;
                    }
                }

                if (fits) {
                    clique.push_back(v);
                    inserted = true;
                    break;
                }
            }

            if (!inserted) {
                cliques.push_back(std::vector<int>{v});
            }
        }

        return static_cast<int>(cliques.size());
    }

    int chooseVertex(
        const std::vector<int>& candidates
    ) const {
        int chosen = candidates.front();
        int highest_degree = -1;

        for (int v : candidates) {
            int degree = 0;

            for (int u : candidates) {
                if (u != v && areAdjacent(v, u)) {
                    ++degree;
                }
            }

            if (degree > highest_degree) {
                highest_degree = degree;
                chosen = v;
            }
        }

        return chosen;
    }

    void saveCurrent() {
        if (current_size_ < best_size_) return;

        const bool new_record = current_size_ > best_size_;

        if (new_record) {
            best_size_ = current_size_;
            best_boards_.clear();
        }

        Board board;
        board.reserve(static_cast<size_t>(current_size_));

        for (int i = 0; i < current_size_; ++i) {
            const int cell = current_[i];
            board.emplace_back(cell / n_, cell % n_);
        }

        best_boards_.push_back(std::move(board));

        if (new_record) {
            NQ_SNAPSHOT(
                best_boards_.back(),
                "new record: " +
                std::to_string(best_size_) + " queens"
            );
        } else {
            NQ_SNAPSHOT(
                best_boards_.back(),
                "another board with " +
                std::to_string(best_size_) + " queens"
            );
        }
    }

    void search(const std::vector<int>& candidates) {
        if (current_size_ +
            cliqueCoverUpperBound(candidates) < best_size_) {
            return;
        }

        if (candidates.empty()) {
            saveCurrent();
            return;
        }

        const int v = chooseVertex(candidates);

        std::vector<int> include_candidates;
        include_candidates.reserve(candidates.size());

        for (int u : candidates) {
            if (u != v && !areAdjacent(v, u)) {
                include_candidates.push_back(u);
            }
        }

        current_[current_size_++] = v;
        search(include_candidates);
        --current_size_;

        std::vector<int> exclude_candidates;
        exclude_candidates.reserve(candidates.size() - 1);

        for (int u : candidates) {
            if (u != v) {
                exclude_candidates.push_back(u);
            }
        }

        search(exclude_candidates);
    }
};

}

std::vector<std::vector<std::pair<int, int>>> solveWalled(
    int n,
    const std::vector<std::string>& grid
) {
    return WalledMaximumIndependentSet(n, grid).solve();
}