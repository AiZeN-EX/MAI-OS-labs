#include "contracts.h"
#include <math.h>

float cos_derivative(float a, float dx) {
    if (!isfinite(a) || !isfinite(dx) || dx == 0) {
        return NAN;
    }
    return (cos((double)a + dx) - cos(a)) / dx;
}

int prime_count(int a, int b) {
    if (a < 1 || a > b) {
        return -1;
    }
    int count = 0;
    for (long long i = a < 2 ? 2 : a; i <= b; i++) {
        int prime = 1;
        for (int j = 2; j < i; j++) {
            if (i % j == 0) {
                prime = 0;
                break;
            }
        }
        count += prime;
    }
    return count;
}
