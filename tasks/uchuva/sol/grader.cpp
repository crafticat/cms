#include <cstdio>
#include <vector>
#include "uchuva.h"

int main() {
    int U, N;
    if (scanf("%d", &U) != 1) return 1;
    if (scanf("%d", &N) != 1) return 1;
    std::vector<long long> P(N);
    for (int i = 0; i < N; ++i) {
        if (scanf("%lld", &P[i]) != 1) return 1;
    }
    long long ans = uchuva(U, N, P);
    printf("%lld\n", ans);
    return 0;
}
