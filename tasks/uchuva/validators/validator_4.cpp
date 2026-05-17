// Validator for subtask 4: "zeroable instances solvable in <= 1000 turns".
//
// Either (a) U is not divisible by min(P), so the test is impossible and the
// guarantee is vacuously satisfied; or (b) the input is feasible at some
// T in [1, 1000].  Feasibility is the same subset-sum-of-powers-of-2 carry
// check as the model solution, restricted to small T so it runs in O(1000*60)
// per validation.
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <vector>

static void die(const char* fmt, ...) {
    std::va_list args;
    va_start(args, fmt);
    std::vfprintf(stderr, fmt, args);
    std::fprintf(stderr, "\n");
    va_end(args);
    std::exit(1);
}

static int tz(long long x) {
    int e = 0;
    while ((x & 1LL) == 0) { x >>= 1; ++e; }
    return e;
}

// Subset-sum feasibility check (powers of 2 only).  For T <= 1000 and
// E <= 40 we have V <= 2^50, so a carry sweep over 62 bits is enough — and
// it avoids the UB of shifting a signed long long by >= 64.
static bool feasible(const long long counts[41], long long V) {
    if (V < 0) return false;
    long long work[63] = {0};
    for (int e = 0; e < 41; ++e) work[e] = counts[e];
    for (int e = 0; e <= 62; ++e) {
        long long bit = (V >> e) & 1LL;
        if (work[e] < bit) return false;
        long long rem = work[e] - bit;
        if (e + 1 <= 62) work[e + 1] += rem / 2;
    }
    return true;
}

int main() {
    long long U;
    int N;
    if (std::scanf("%lld", &U) != 1) die("could not read U");
    if (U < 1 || U > 1000000000LL) die("U=%lld out of [1, 1e9]", U);
    if (std::scanf("%d", &N) != 1) die("could not read N");
    if (N < 1 || N > 100000) die("N=%d out of [1, 1e5]", N);
    std::vector<long long> P(N);
    for (int i = 0; i < N; ++i) {
        if (std::scanf("%lld", &P[i]) != 1) die("could not read P[%d]", i);
        if (P[i] < 1 || P[i] > (1LL << 40))
            die("P[%d]=%lld out of [1, 2^40]", i, P[i]);
        if (P[i] & (P[i] - 1))
            die("P[%d]=%lld is not a power of 2", i, P[i]);
    }
    int c;
    while ((c = std::getchar()) != EOF)
        if (c != ' ' && c != '\n' && c != '\t' && c != '\r')
            die("unexpected trailing character: '%c'", c);

    long long minP = *std::min_element(P.begin(), P.end());
    bool impossible = (U % minP != 0);
    if (impossible) return 0;  // -1 case is vacuously fine

    long long counts[41] = {0};
    long long S = 0;
    for (long long T = 1; T <= 1000; ++T) {
        long long p = P[(size_t)((T - 1) % N)];
        counts[tz(p)]++;
        S += p;
        if (S < U) continue;
        if (((S - U) & 1LL) != 0) continue;
        long long V = (S - U) / 2;
        if (feasible(counts, V)) return 0;  // feasible at this T <= 1000
    }
    die("subtask 4 guarantee violated: U=%lld is solvable but not in <= 1000 "
        "turns", U);
    return 1;
}
