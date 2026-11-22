#include <cstdint>
#include <string>
#include <vector>

#include "nqueens.h"

namespace {

const long long REJECT_EVERY = 1000;

}  
std::vector<std::vector<int>> solveHoles(int n, const std::vector<std::string>& grid) {
  std::vector<std::vector<int>> solutions;
  if (n <= 0 || n > 12) {
    return solutions;
  }

  // 1. Prekomputasi mask sel bebas (bukan hole) pada setiap baris
  int free_mask[16];
  for (int r = 0; r < n; ++r) {
    int mask = 0;
    for (int c = 0; c < n; ++c) {
      if (grid[r][c] != 'H') {
        mask |= (1 << c);
      }
    }
    free_mask[r] = mask;
    // Jika sebuah baris seluruhnya berisi hole, N ratu tidak mungkin ditempatkan
    if (mask == 0) {
      return solutions;
    }
  }

  // Kasus trivial N = 1
  if (n == 1) {
    if (free_mask[0] & 1) {
      solutions.push_back({0});
      NQ_SNAPSHOT(nq::queensOf(solutions.back()), "solution 1");
    }
    return solutions;
  }

  const int last_row = n - 1;

  // Search state pada stack memory (menghindari rekursi dan struktur data dinamis)
  int cols_mask[16];
  int diag1_mask[16];
  int diag2_mask[16];
  int avail_mask[16];
  std::vector<int> current(n, -1);

  // Inisialisasi baris pertama (row 0)
  int r = 0;
  cols_mask[0] = 0;
  diag1_mask[0] = 0;
  diag2_mask[0] = 0;
  avail_mask[0] = free_mask[0];

  long long rejected = 0;

  // DFS Backtracking Iteratif
  while (r >= 0) {
    if (!avail_mask[r]) {
      current[r] = -1;
      --r;
      continue;
    }

    // Ambil kolom valid berikutnya menggunakan lowest set bit
    const int bit = avail_mask[r] & (-avail_mask[r]);
    avail_mask[r] &= (avail_mask[r] - 1);
    current[r] = __builtin_ctz(bit);

    if (r == last_row) {
      // Seluruh N ratu berhasil ditempatkan tanpa konflik dan tanpa berdiri di atas hole
      solutions.push_back(current);
      NQ_SNAPSHOT(nq::queensOf(current), "solution " + std::to_string(solutions.size()));

      // Habiskan sisa kemungkinan kolom valid pada baris terakhir
      while (avail_mask[r]) {
        const int next_bit = avail_mask[r] & (-avail_mask[r]);
        avail_mask[r] &= (avail_mask[r] - 1);
        current[r] = __builtin_ctz(next_bit);
        solutions.push_back(current);
        NQ_SNAPSHOT(nq::queensOf(current), "solution " + std::to_string(solutions.size()));
      }
      current[r] = -1;
      --r;
    } else {
      // Hitung bitmask konflik untuk baris berikutnya (r + 1)
      const int next_r = r + 1;
      const int next_cols = cols_mask[r] | bit;
      const int next_diag1 = (diag1_mask[r] | bit) << 1;
      const int next_diag2 = (diag2_mask[r] | bit) >> 1;
      // Posisi valid di baris r+1: sel bebas DAN tidak diserang kolom / kedua diagonal
      const int next_avail = free_mask[next_r] & ~(next_cols | next_diag1 | next_diag2);

      // Pruning: jika tidak ada kolom valid yang tersisa di baris r+1, jangan ekspansi
      if (next_avail) {
        cols_mask[next_r] = next_cols;
        diag1_mask[next_r] = next_diag1;
        diag2_mask[next_r] = next_diag2;
        avail_mask[next_r] = next_avail;
        r = next_r;
      } else {
        // Cabang ter-pruning: dead-end terdeteksi dini
        if (snapshotsEnabled() && (++rejected == 1 || rejected % REJECT_EVERY == 0)) {
          snapshot(nq::queensOf(current), "dead end at row " + std::to_string(next_r));
        }
      }
    }
  }

  return solutions;
}
