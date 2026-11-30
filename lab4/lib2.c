#include "contracts.h"
#include <math.h>
#include <stdlib.h>

float cos_derivative(float a, float dx) {
    if (!isfinite(a) || !isfinite(dx) || dx == 0) {
        return NAN;
    }
    return (cos((double)a + dx) - cos((double)a - dx)) / (2.0 * dx);
}

int prime_count(int a, int b) {
    if (a < 1 || a > b) {
        return -1;
    }
    unsigned char *composite = calloc((size_t)b + 1, 1);
    if (composite == NULL) {
        return -1;
    }
    for (size_t i = 2; i <= (size_t)b / i; i++) {
        if (!composite[i]) {
            for (size_t j = i * i; j <= (size_t)b; j += i) {
                composite[j] = 1;
            }
        }
    }
    int count = 0;
    for (size_t i = a < 2 ? 2 : a; i <= (size_t)b; i++) {
        if (!composite[i]) {
            count++;
        }
    }
    free(composite);
    return count;
}
