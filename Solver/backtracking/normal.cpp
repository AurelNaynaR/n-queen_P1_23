#include <cstdint>
#include <string>
#include <vector>

#include "nqueens.h"

namespace {

// Jumlah solusi valid untuk N = 0..12 berdasarkan OEIS A000170.
// Digunakan untuk pre-alokasi memori (reserve) pada vector solusi sehingga tidak terjadi
// realokasi berulang dan overhead heap selama proses pencarian.
constexpr int SOLUTION_COUNTS[] = {
    0, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200
};

// Interval pencatatan snapshot dead-end pada Debug Run
const long long REJECT_EVERY = 1000;

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
  std::vector<std::vector<int>> solutions;
  if (n <= 0 || n > 12) {
    return solutions;
  }

  // Pre-alokasi kapasitas vector solusi di awal untuk meminimalkan alokasi heap
  solutions.reserve(SOLUTION_COUNTS[n]);

  if (n == 1) {
    solutions.push_back({0});
    NQ_SNAPSHOT(nq::queensOf(solutions.back()), "solution 1");
    return solutions;
  }

  const int all_ones = (1 << n) - 1;
  const int last_row = n - 1;

  // State pencarian pada call stack (menghindari dynamic data structures dan alokasi heap)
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
  avail_mask[0] = all_ones;

  long long rejected = 0;

  // DFS Backtracking Iteratif
  while (r >= 0) {
    if (!avail_mask[r]) {
      // Tidak ada kolom tersisa yang valid pada baris ini: Backtrack
      current[r] = -1;
      --r;
      continue;
    }

    // Ambil kolom valid berikutnya menggunakan bitwise lowest-set-bit isolation
    const int bit = avail_mask[r] & (-avail_mask[r]);
    avail_mask[r] &= (avail_mask[r] - 1);
    current[r] = __builtin_ctz(bit);

    if (r == last_row) {
      // Seluruh N ratu telah berhasil ditempatkan tanpa konflik: Simpan solusi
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
      // Hitung bitmask ancaman untuk baris berikutnya (r + 1)
      const int next_r = r + 1;
      const int next_cols = cols_mask[r] | bit;
      const int next_diag1 = (diag1_mask[r] | bit) << 1;
      const int next_diag2 = (diag2_mask[r] | bit) >> 1;
      const int next_avail = all_ones & ~(next_cols | next_diag1 | next_diag2);

      // Pruning: Hanya lanjut ke baris berikutnya jika terdapat kolom yang valid
      if (next_avail) {
        cols_mask[next_r] = next_cols;
        diag1_mask[next_r] = next_diag1;
        diag2_mask[next_r] = next_diag2;
        avail_mask[next_r] = next_avail;
        r = next_r;
      } else {
        // Cabang ter-pruning: konflik terdeteksi secara dini
        if (snapshotsEnabled() && (++rejected == 1 || rejected % REJECT_EVERY == 0)) {
          snapshot(nq::queensOf(current), "dead end: no valid column at row " + std::to_string(next_r));
        }
      }
    }
  }

  return solutions;
}
