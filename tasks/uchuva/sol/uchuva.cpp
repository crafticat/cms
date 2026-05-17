#include "uchuva.h"
#include <algorithm>
#include <climits>
#include <vector>

// ============================================================================
// Uchuva — model solution.
// ============================================================================
//
// PROBLEM
//   Display starts at U.  At turn t (1-indexed) we see p_t = P[(t-1) mod N],
//   a power of two; press + or - to add/subtract it.  Find the smallest T
//   such that after T turns the display is 0, or -1 if impossible.
//
// REFORMULATION
//   Start every turn at "-".  Then doing T turns of "-" leaves display at
//   U - S(T) where S(T) = sum of p_1..p_T.  Flipping turn t from "-" to "+"
//   adds 2 * p_t = 2^{e_t + 1} to the display.  So we need to climb the gap
//
//      S(T) - U
//
//   using non-negative integer multiples of 2^{e+1}, with at most c_e flips
//   at exponent e (c_e being the count of 2^e among p_1..p_T).
//
//   Equivalently, dividing by 2 (which forces S(T) - U to be even):
//
//      target V := (S(T) - U) / 2  must be a subset sum of the multiset
//                                  {c_e copies of 2^e}.
//
// FEASIBILITY (subset sum of powers of two)
//   Process bits of V from least significant up.  At bit e we have c_e
//   copies of 2^e available (plus carries from below).  Take exactly bit_e(V)
//   of them; the rest pair up — every two leftover copies of 2^e behave like
//   one copy of 2^{e+1}, so floor((c_e - bit_e(V)) / 2) carries to the next
//   bit.  If at any bit the available count is less than bit_e(V), V is not
//   achievable.
//
// -1 DETECTION
//   Every move is a multiple of 2^E_min where E_min = min over i of log2(P[i]).
//   So 2^E_min must divide U.  Dividing through by 2^E_min reduces to the
//   case min(P) = 1, in which a solution always exists.
//
// MINIMIZING T  (the period trick — credit to user)
//   For each r in [0, 2N), let f_r(k) := feasible at T = k * 2N + r.
//   Extending T by 2N — using +-signs on one full cycle and --signs on the
//   next — leaves the result unchanged, so f_r is *monotone non-decreasing*
//   in k.  We binary-search the smallest such k for each r, and the answer
//   is the minimum over r of k_r * 2N + r.
//
// COMPLEXITY
//   Per cycle-residue r we run O(log K_max) feasibility checks of O(60)
//   bits each; K_max is bounded by ~U so log ≈ 30.  Total O(N · log U · 60)
//   which is comfortably under the 1 s limit at N ≤ 1e5.
//
//   Intermediate sums (S, V) can reach ~U · max(P) ≈ 1e9 · 2^40, which
//   exceeds 64 bits, so a few quantities use __int128.  Per-bit counts c_e
//   stay within ~k · 2 · cnt_e ≤ 2 · 1e9 · 1e5 = 2e14, which fits in int64.
// ============================================================================

namespace {

using i128 = __int128_t;

constexpr int MAX_E       = 41;  // P[i] = 2^E with 0 ≤ E ≤ 40
constexpr int CARRY_LIMIT = 90;  // V's max bit ≈ 85; loop to 90 for slack

int tz(long long x) {
    // P[i] is a power of two and ≥ 1.
    int e = 0;
    while ((x & 1LL) == 0) { x >>= 1; ++e; }
    return e;
}

// Returns true iff V can be written as a subset sum of the multiset
// described by `counts` (counts[e] = number of copies of 2^e).
bool feasible_subset(const long long counts[MAX_E], i128 V) {
    if (V < 0) return false;
    long long work[CARRY_LIMIT + 1];
    for (int e = 0; e < MAX_E; ++e)            work[e] = counts[e];
    for (int e = MAX_E; e <= CARRY_LIMIT; ++e) work[e] = 0;

    i128 v = V;
    for (int e = 0; e <= CARRY_LIMIT; ++e) {
        long long bit = (long long)(v & 1);
        if (work[e] < bit) return false;
        long long rem = work[e] - bit;
        if (e + 1 <= CARRY_LIMIT) work[e + 1] += rem / 2;
        v >>= 1;
    }
    // Any leftover bits of V above CARRY_LIMIT mean we ran out of budget.
    return v == 0;
}

}  // namespace

long long uchuva(int U_in, int N, std::vector<long long> P) {
    const long long U = U_in;

    // ---- -1 detection. -------------------------------------------------
    long long minP = *std::min_element(P.begin(), P.end());
    if (U % minP != 0) return -1;

    const long long Un = U / minP;
    std::vector<long long> Pn(N);
    for (int i = 0; i < N; ++i) Pn[i] = P[i] / minP;

    // ---- Subtask 1 closed form: N = 1, normalized P[0] = 1. ------------
    if (N == 1) return Un;

    // ---- Per-cycle statistics. ----------------------------------------
    long long S_P = 0;
    long long cnt[MAX_E] = {0};
    for (long long p : Pn) {
        S_P += p;
        cnt[tz(p)]++;
    }

    const int M = 2 * N;

    // K_max bounds the search. Empirically T ≤ 2 * Un in the worst cases
    // (e.g. P = [1, 2^40] with Un close to its limit), so k ≤ Un/N suffices.
    // Add slack and a small N to cover degenerate cycles.
    const long long K_max = (Un / N) + (long long)N + 16;

    long long best = LLONG_MAX;

    // Running prefix stats: pre_e[e] / pre_S reflect the first r turns.
    long long pre_e[MAX_E] = {0};
    long long pre_S = 0;

    for (int r = 0; r < M; ++r) {
        // Early termination — for this r the smallest reachable T is at
        // least r (with k = 0), so once r ≥ best we can never improve.
        if ((long long)r >= best) break;

        // Parity gate: S(T) - U must be even. S(T) = k * 2 * S_P + pre_S
        // and k * 2 * S_P is always even, so the parity is determined by
        // pre_S and Un.
        if (((pre_S - Un) & 1LL) == 0) {
            // Lower bound on k from S(T) ≥ Un (else V < 0).
            long long k_min = (r == 0) ? 1 : 0;
            if (pre_S < Un) {
                long long denom = 2 * S_P;
                long long need  = Un - pre_S;
                long long ceil_k = (need + denom - 1) / denom;
                if (ceil_k > k_min) k_min = ceil_k;
            }

            // Skip if the smallest T for this r already exceeds best.
            i128 t_lo = (i128)k_min * M + r;
            if (t_lo < (i128)best) {
                auto check = [&](long long k) -> bool {
                    long long c[MAX_E];
                    for (int e = 0; e < MAX_E; ++e)
                        c[e] = k * 2 * cnt[e] + pre_e[e];
                    i128 S = (i128)k * 2 * S_P + pre_S;
                    if (S < (i128)Un) return false;
                    i128 V = (S - (i128)Un) / 2;
                    return feasible_subset(c, V);
                };

                if (check(K_max)) {
                    long long lo = k_min, hi = K_max;
                    while (lo < hi) {
                        long long mid = lo + (hi - lo) / 2;
                        if (check(mid)) hi = mid;
                        else             lo = mid + 1;
                    }
                    i128 T128 = (i128)lo * M + r;
                    if (T128 < (i128)best) best = (long long)T128;
                }
            }
        }

        // Advance prefix by one turn — the (r+1)-th turn corresponds to
        // cycle position r % N.
        int idx = r % N;
        pre_S += Pn[idx];
        pre_e[tz(Pn[idx])]++;
    }

    if (best == LLONG_MAX) return -1;
    return best;
}
