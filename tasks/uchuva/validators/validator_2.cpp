// Validator for subtask 2: "subtract-only suffices whenever zeroable".
//
// Concretely: either (a) U is not divisible by min(P), so the test is the
// -1 case and the guarantee is vacuously satisfied; or (b) there exists some
// T >= 1 such that the cyclic prefix sum of P equals U exactly.
//
// (Proof that this is the right characterization: prefix(T) is strictly
// increasing in T, so any signed-sum solution at T < T_sub has absolute
// value <= prefix(T) < U.  Thus when subtract-only works at T_sub it is the
// unique minimum, and when it doesn't work the only other valid input is
// the impossible one.)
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

    long long S_P = 0;
    for (long long p : P) S_P += p;

    bool subtract_only_ok = false;
    long long pre = 0;
    for (int r = 0; r <= N; ++r) {
        long long need = U - pre;
        if (need >= 0 && need % S_P == 0) {
            long long k = need / S_P;
            if (r > 0 || k >= 1) { subtract_only_ok = true; break; }
        }
        if (r < N) pre += P[r];
    }

    if (!impossible && !subtract_only_ok)
        die("subtask 2 guarantee violated: U=%lld is solvable but not by "
            "subtract-only (no cyclic prefix sum equals U)", U);
    return 0;
}
