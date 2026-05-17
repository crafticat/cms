// Validator for subtask 3: N must be exactly 2.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>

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
    if (N != 2) die("subtask 3 requires N=2 (got N=%d)", N);
    for (int i = 0; i < 2; ++i) {
        long long p;
        if (std::scanf("%lld", &p) != 1) die("could not read P[%d]", i);
        if (p < 1 || p > (1LL << 40)) die("P[%d]=%lld out of [1, 2^40]", i, p);
        if (p & (p - 1))              die("P[%d]=%lld is not a power of 2", i, p);
    }
    int c;
    while ((c = std::getchar()) != EOF)
        if (c != ' ' && c != '\n' && c != '\t' && c != '\r')
            die("unexpected trailing character: '%c'", c);
    return 0;
}
