#include <cstdint>
#include <string>
#include <vector>

#include "nqueens.h"

namespace {

const long long REJECT_EVERY = 1000;

}  // namespace

std::vector<std::vector<int>> solvePreplaced(int n, const std::vector<std::pair<int, int>>& preplaced) {
  std::vector<std::vector<int>> solutions;
  if (n <= 0 || n > 12) {
    return solutions;
  }

  // Jika jumlah preplaced queen melebihi ukuran papan N, konfigurasi dipastikan tidak valid
  if (static_cast<int>(preplaced.size()) > n) {
    return solutions;
  }

  // 1. Validasi awal & catat posisi serta bitmask ratu pre-placed
  int fixedCol[16];
  for (int i = 0; i < n; ++i) fixedCol[i] = -1;

  int preplaced_cols = 0;
  int preplaced_diag1 = 0;  // main diagonal: r - c + n - 1 (rentang: 0 .. 2n-2)
  int preplaced_diag2 = 0;  // secondary diagonal: r + c (rentang: 0 .. 2n-2)

  for (const auto& q : preplaced) {
    const int r = q.first;
    const int c = q.second;
    // Koordinat di luar batas papan [0, n-1]
    if (r < 0 || r >= n || c < 0 || c >= n) return solutions;
    // Konflik dua ratu pada baris yang sama
    if (fixedCol[r] != -1) return solutions;
    fixedCol[r] = c;

    const int col_bit = (1 << c);
    const int d1_bit = (1 << (r - c + n - 1));
    const int d2_bit = (1 << (r + c));

    // Konflik antar sesama ratu pre-placed (kolom atau diagonal sama)
    if ((preplaced_cols & col_bit) || (preplaced_diag1 & d1_bit) || (preplaced_diag2 & d2_bit)) {
      return solutions;
    }
    preplaced_cols |= col_bit;
    preplaced_diag1 |= d1_bit;
    preplaced_diag2 |= d2_bit;
  }

  // Template larik solusi: inisialisasi baris terkunci dengan kolomnya masing-masing
  std::vector<int> current(n, -1);
  for (int r = 0; r < n; ++r) {
    if (fixedCol[r] >= 0) current[r] = fixedCol[r];
  }

  // 2. Kumpulkan baris bebas (lewati baris yang sudah memiliki queen)
  int free_rows[16];
  int num_free = 0;
  for (int r = 0; r < n; ++r) {
    if (fixedCol[r] < 0) {
      free_rows[num_free++] = r;
    }
  }

  // Jika seluruh N ratu sudah terkunci dan tidak ada konflik
  if (num_free == 0) {
    solutions.push_back(current);
    NQ_SNAPSHOT(nq::queensOf(current), "solution 1");
    return solutions;
  }

  // 3. Pre-komputasi bitmask ancaman seluruh queen preplaced pada setiap baris bebas
  int preplaced_attack[16];
  for (int i = 0; i < num_free; ++i) {
    const int r = free_rows[i];
    int mask = preplaced_cols;
    for (const auto& q : preplaced) {
      const int c1 = r - q.first + q.second;
      if (c1 >= 0 && c1 < n) mask |= (1 << c1);
      const int c2 = q.first + q.second - r;
      if (c2 >= 0 && c2 < n) mask |= (1 << c2);
    }
    preplaced_attack[i] = mask;
  }

  const int all_ones = (1 << n) - 1;
  const int last_idx = num_free - 1;

  // Search state pada stack memory (menghindari rekursi & struktur data dinamis)
  int cols_mask[16];
  int diag1_mask[16];
  int diag2_mask[16];
  int avail_mask[16];

  int idx = 0;
  cols_mask[0] = 0;
  diag1_mask[0] = 0;
  diag2_mask[0] = 0;
  avail_mask[0] = all_ones & ~preplaced_attack[0];

  long long rejected = 0;

  // DFS Backtracking Iteratif hanya pada baris bebas
  while (idx >= 0) {
    if (!avail_mask[idx]) {
      current[free_rows[idx]] = -1;
      --idx;
      continue;
    }

    // Ambil kolom valid berikutnya menggunakan lowest set bit
    const int bit = avail_mask[idx] & (-avail_mask[idx]);
    avail_mask[idx] &= (avail_mask[idx] - 1);
    current[free_rows[idx]] = __builtin_ctz(bit);

    if (idx == last_idx) {
      // Seluruh baris bebas terisi tanpa konflik: simpan solusi
      solutions.push_back(current);
      NQ_SNAPSHOT(nq::queensOf(current), "solution " + std::to_string(solutions.size()));

      // Habiskan sisa kemungkinan kolom valid pada baris bebas terakhir
      while (avail_mask[idx]) {
        const int next_bit = avail_mask[idx] & (-avail_mask[idx]);
        avail_mask[idx] &= (avail_mask[idx] - 1);
        current[free_rows[idx]] = __builtin_ctz(next_bit);
        solutions.push_back(current);
        NQ_SNAPSHOT(nq::queensOf(current), "solution " + std::to_string(solutions.size()));
      }
      current[free_rows[idx]] = -1;
      --idx;
    } else {
      // Hitung delta pergeseran diagonal ke baris bebas berikutnya
      const int next_idx = idx + 1;
      const int delta = free_rows[next_idx] - free_rows[idx];
      const int next_cols = cols_mask[idx] | bit;
      const int next_diag1 = (diag1_mask[idx] | bit) << delta;
      const int next_diag2 = (diag2_mask[idx] | bit) >> delta;
      const int next_avail = all_ones & ~(next_cols | next_diag1 | next_diag2 | preplaced_attack[next_idx]);

      // Pruning: jika tidak ada kolom valid di baris bebas berikutnya, jangan ekspansi
      if (next_avail) {
        cols_mask[next_idx] = next_cols;
        diag1_mask[next_idx] = next_diag1;
        diag2_mask[next_idx] = next_diag2;
        avail_mask[next_idx] = next_avail;
        idx = next_idx;
      } else {
        // Cabang ter-pruning: dead-end terdeteksi dini
        if (snapshotsEnabled() && (++rejected == 1 || rejected % REJECT_EVERY == 0)) {
          snapshot(nq::queensOf(current), "dead end at row " + std::to_string(free_rows[next_idx]));
        }
      }
    }
  }

  return solutions;
}
