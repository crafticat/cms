// Validator for subtask 0 (samples). Enforces only the global bounds from
// the statement: 1 <= U <= 1e9, 1 <= N <= 1e5, P[i] = 2^E with 0 <= E <= 40.
//
// CMS invokes:  ./validator input.txt output.txt
// stdin is the test input.  Exit 0 = pass, non-zero (with stderr) = fail.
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

static long long U;
static int N;
static std::vector<long long> P;

static void read_input() {
    if (std::scanf("%lld", &U) != 1) die("could not read U");
    if (U < 1 || U > 1000000000LL) die("U=%lld out of [1, 1e9]", U);
    if (std::scanf("%d", &N) != 1) die("could not read N");
    if (N < 1 || N > 100000)       die("N=%d out of [1, 1e5]", N);
    P.assign(N, 0);
    for (int i = 0; i < N; ++i) {
        if (std::scanf("%lld", &P[i]) != 1) die("could not read P[%d]", i);
        if (P[i] < 1 || P[i] > (1LL << 40))
            die("P[%d]=%lld out of [1, 2^40]", i, P[i]);
        if (P[i] & (P[i] - 1))
            die("P[%d]=%lld is not a power of 2", i, P[i]);
    }
    int c;
    while ((c = std::getchar()) != EOF) {
        if (c != ' ' && c != '\n' && c != '\t' && c != '\r')
            die("unexpected trailing character: '%c' (%d)", c, c);
    }
}

int main() {
    read_input();
    return 0;
}
