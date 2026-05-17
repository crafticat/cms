// =============================================================================
// Uchuva test generator.
//
// Usage: ./generator <mode> <args...>
//
// Always writes a valid testcase to stdout in the format expected by the
// grader:
//     U
//     N
//     P[0] P[1] ... P[N-1]
//
// Bounds enforced internally: 1 <= U <= 1e9, 1 <= N <= 1e5, P[i] = 2^E with
// 0 <= E <= 40.  If a mode would emit an out-of-bounds testcase it exits
// non-zero so the build script can retry with a different seed.
//
// Modes
// -----
//   n1                <U> <E>
//       N=1, P=[2^E].
//
//   uniform           <seed> <N> <U_max> <E_max>
//       N random exponents in [0, E_max]; U random in [1, U_max].
//       At least one P[i] is forced to be the minimum exponent 0 so that
//       solvability is broadly likely; -1 cases are produced by `impossible`.
//
//   path1big          <U> <k>
//       N=2, P=[1, 2^k].  The classic "one small one huge" adversary.  Forces
//       cycle-period reasoning on subtask 5 (T_min can reach 2*U).
//
//   sparse_one        <seed> <N> <U> <k>
//       One P[i]=1 (position random), all other P[j]=2^k.
//
//   bits_all_one      <seed> <N> <K> <E_max>
//       U = 2^K - 1 (all low bits set).  Random P with at least one 1.
//
//   subtract_only     <seed> <N> <T_sub> <E_max> <U_max>
//       Picks a random cycle and sets U to the cyclic prefix sum at T_sub
//       turns, so subtract-only solves at exactly T_sub.  Rejects if the
//       resulting U is out of bounds.
//
//   mixed_required    <seed> <N> <T> <E_max> <U_max>
//       Random cycle, random ±1 signs at T turns, U := -Σ s_i p_i.
//       After construction, the generator runs an internal subtract-only
//       check; if subtract-only ALSO solves this U it exits non-zero (so the
//       build script reseeds).  Guarantees the test really exercises
//       mixed-sign reasoning.
//
//   impossible        <seed> <N> <U_max> <E_min> <E_max>
//       All P[i] = 2^E with E in [E_min, E_max], and at least one P[i]=2^E_min.
//       U random in [1, U_max] but NOT divisible by 2^E_min.  Expected: -1.
//
//   single            <U> <N> <P...>
//       Hand-crafted: emit exactly the given U, N, P[0..N-1].
// =============================================================================
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

using std::vector;
using std::string;

static constexpr long long U_HARD_MAX = 1'000'000'000LL;
static constexpr int       N_HARD_MAX = 100'000;
static constexpr int       E_HARD_MAX = 40;

static void emit(long long U, const vector<long long>& P) {
    if (U < 1 || U > U_HARD_MAX) {
        std::fprintf(stderr, "generator: U=%lld out of bounds\n", U);
        std::exit(2);
    }
    if ((int)P.size() < 1 || (int)P.size() > N_HARD_MAX) {
        std::fprintf(stderr, "generator: N=%zu out of bounds\n", P.size());
        std::exit(2);
    }
    for (long long p : P) {
        if (p < 1 || (p & (p - 1)) != 0) {
            std::fprintf(stderr, "generator: P[i]=%lld not a power of 2\n", p);
            std::exit(2);
        }
        int e = 0; long long t = p; while (t > 1) { t >>= 1; ++e; }
        if (e > E_HARD_MAX) {
            std::fprintf(stderr, "generator: exponent %d > %d\n", e, E_HARD_MAX);
            std::exit(2);
        }
    }
    std::printf("%lld\n%d\n", U, (int)P.size());
    for (size_t i = 0; i < P.size(); ++i)
        std::printf("%lld%c", P[i], i + 1 == P.size() ? '\n' : ' ');
}

// True iff there's a T >= 1 with cyclic prefix sum of P equal to target.
static bool subtract_only_solvable(long long target, const vector<long long>& P) {
    int N = (int)P.size();
    long long S_P = 0;
    for (long long p : P) S_P += p;
    long long pre = 0;
    for (int r = 0; r <= N; ++r) {
        long long need = target - pre;
        if (need >= 0 && (S_P == 0 ? need == 0 : need % S_P == 0)) {
            long long k = (S_P == 0) ? 0 : need / S_P;
            if (r > 0 || k >= 1) return true;
        }
        if (r < N) pre += P[r];
    }
    return false;
}

static int parse_int(const char* s) { return std::atoi(s); }
static long long parse_ll(const char* s) { return std::atoll(s); }

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <mode> <args...>\n", argv[0]);
        return 1;
    }
    string mode = argv[1];

    // -------------------------------------------------------------------
    if (mode == "n1") {
        if (argc != 4) { std::fprintf(stderr, "n1 <U> <E>\n"); return 1; }
        long long U = parse_ll(argv[2]);
        int E = parse_int(argv[3]);
        emit(U, {1LL << E});
        return 0;
    }

    // -------------------------------------------------------------------
    if (mode == "single") {
        // single <U> <N> <P0> <P1> ...
        if (argc < 4) { std::fprintf(stderr, "single <U> <N> <P...>\n"); return 1; }
        long long U = parse_ll(argv[2]);
        int N = parse_int(argv[3]);
        if (argc != 4 + N) { std::fprintf(stderr, "single: expected %d P values\n", N); return 1; }
        vector<long long> P(N);
        for (int i = 0; i < N; ++i) P[i] = parse_ll(argv[4 + i]);
        emit(U, P);
        return 0;
    }

    // -------------------------------------------------------------------
    if (mode == "uniform") {
        if (argc != 6) { std::fprintf(stderr, "uniform <seed> <N> <U_max> <E_max>\n"); return 1; }
        uint32_t seed = (uint32_t)parse_ll(argv[2]);
        int N         = parse_int(argv[3]);
        long long U_max = parse_ll(argv[4]);
        int E_max     = parse_int(argv[5]);
        std::mt19937 rng(seed);
        vector<long long> P(N);
        // Force at least one P[i]=1 so the test is broadly solvable.
        P[0] = 1;
        for (int i = 1; i < N; ++i) {
            int e = std::uniform_int_distribution<int>(0, E_max)(rng);
            P[i] = 1LL << e;
        }
        std::shuffle(P.begin(), P.end(), rng);
        long long U = std::uniform_int_distribution<long long>(1, U_max)(rng);
        emit(U, P);
        return 0;
    }

    // -------------------------------------------------------------------
    if (mode == "path1big") {
        if (argc != 4) { std::fprintf(stderr, "path1big <U> <k>\n"); return 1; }
        long long U = parse_ll(argv[2]);
        int k = parse_int(argv[3]);
        emit(U, {1LL, 1LL << k});
        return 0;
    }

    // -------------------------------------------------------------------
    if (mode == "sparse_one") {
        if (argc != 6) { std::fprintf(stderr, "sparse_one <seed> <N> <U> <k>\n"); return 1; }
        uint32_t seed = (uint32_t)parse_ll(argv[2]);
        int N = parse_int(argv[3]);
        long long U = parse_ll(argv[4]);
        int k = parse_int(argv[5]);
        std::mt19937 rng(seed);
        vector<long long> P(N, 1LL << k);
        int pos = std::uniform_int_distribution<int>(0, N - 1)(rng);
        P[pos] = 1;
        emit(U, P);
        return 0;
    }

    // -------------------------------------------------------------------
    if (mode == "bits_all_one") {
        if (argc != 6) { std::fprintf(stderr, "bits_all_one <seed> <N> <K> <E_max>\n"); return 1; }
        uint32_t seed = (uint32_t)parse_ll(argv[2]);
        int N = parse_int(argv[3]);
        int K = parse_int(argv[4]);
        int E_max = parse_int(argv[5]);
        std::mt19937 rng(seed);
        vector<long long> P(N);
        P[0] = 1;
        for (int i = 1; i < N; ++i) {
            int e = std::uniform_int_distribution<int>(0, E_max)(rng);
            P[i] = 1LL << e;
        }
        std::shuffle(P.begin(), P.end(), rng);
        long long U = (1LL << K) - 1;
        emit(U, P);
        return 0;
    }

    // -------------------------------------------------------------------
    if (mode == "subtract_only") {
        if (argc != 7) {
            std::fprintf(stderr, "subtract_only <seed> <N> <T_sub> <E_max> <U_max>\n");
            return 1;
        }
        uint32_t seed = (uint32_t)parse_ll(argv[2]);
        int N = parse_int(argv[3]);
        long long T_sub = parse_ll(argv[4]);
        int E_max = parse_int(argv[5]);
        long long U_max = parse_ll(argv[6]);
        std::mt19937 rng(seed);
        vector<long long> P(N);
        for (int i = 0; i < N; ++i) {
            int e = std::uniform_int_distribution<int>(0, E_max)(rng);
            P[i] = 1LL << e;
        }
        long long U = 0;
        for (long long t = 0; t < T_sub; ++t) {
            U += P[(size_t)(t % N)];
            if (U > U_max) {
                std::fprintf(stderr, "subtract_only: U exceeds U_max during build\n");
                return 3;
            }
        }
        if (U == 0) return 3;
        emit(U, P);
        return 0;
    }

    // -------------------------------------------------------------------
    if (mode == "mixed_required") {
        if (argc != 7) {
            std::fprintf(stderr, "mixed_required <seed> <N> <T> <E_max> <U_max>\n");
            return 1;
        }
        uint32_t seed = (uint32_t)parse_ll(argv[2]);
        int N = parse_int(argv[3]);
        long long T = parse_ll(argv[4]);
        int E_max = parse_int(argv[5]);
        long long U_max = parse_ll(argv[6]);
        std::mt19937 rng(seed);
        vector<long long> P(N);
        // Always include at least one 1 so the test is plausibly solvable.
        P[0] = 1;
        for (int i = 1; i < N; ++i) {
            int e = std::uniform_int_distribution<int>(0, E_max)(rng);
            P[i] = 1LL << e;
        }
        std::shuffle(P.begin(), P.end(), rng);
        long long sum = 0;
        std::bernoulli_distribution coin(0.5);
        for (long long t = 0; t < T; ++t) {
            long long p = P[(size_t)(t % N)];
            int s = coin(rng) ? +1 : -1;
            sum += (long long)s * p;
        }
        long long U = -sum;
        if (U <= 0 || U > U_max) return 3;  // reseed
        if (subtract_only_solvable(U, P)) return 4;  // subtract-only also works — reject
        emit(U, P);
        return 0;
    }

    // -------------------------------------------------------------------
    if (mode == "impossible") {
        if (argc != 7) {
            std::fprintf(stderr, "impossible <seed> <N> <U_max> <E_min> <E_max>\n");
            return 1;
        }
        uint32_t seed = (uint32_t)parse_ll(argv[2]);
        int N = parse_int(argv[3]);
        long long U_max = parse_ll(argv[4]);
        int E_min = parse_int(argv[5]);
        int E_max = parse_int(argv[6]);
        if (E_min < 1) return 1;  // no impossibility with E_min=0 (since 2^0=1 always divides)
        std::mt19937 rng(seed);
        vector<long long> P(N);
        P[0] = 1LL << E_min;
        for (int i = 1; i < N; ++i) {
            int e = std::uniform_int_distribution<int>(E_min, E_max)(rng);
            P[i] = 1LL << e;
        }
        std::shuffle(P.begin(), P.end(), rng);
        long long modv = 1LL << E_min;
        long long U;
        for (int tries = 0; tries < 1000; ++tries) {
            U = std::uniform_int_distribution<long long>(1, U_max)(rng);
            if (U % modv != 0) { emit(U, P); return 0; }
        }
        return 3;
    }

    std::fprintf(stderr, "unknown mode: %s\n", mode.c_str());
    return 1;
}
