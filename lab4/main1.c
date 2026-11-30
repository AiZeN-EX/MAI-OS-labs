#include "contracts.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

int main(void) {
    char line[256], command[16], extra;
    float a, dx;
    int left, right, offset;
    while (fgets(line, sizeof(line), stdin)) {
        if (sscanf(line, "%15s%n", command, &offset) != 1) {
            continue;
        }
        if (strcmp(command, "1") == 0 &&
            sscanf(line + offset, "%f %f %c", &a, &dx, &extra) == 2) {
            float result = cos_derivative(a, dx);
            if (isfinite(result)) {
                printf("Производная: %.6f\n", result);
            } else {
                fprintf(stderr, "Ошибка вычисления производной\n");
            }
        } else if (strcmp(command, "2") == 0 &&
                   sscanf(line + offset, "%d %d %c", &left, &right, &extra) == 2) {
            int result = prime_count(left, right);
            if (result >= 0) {
                printf("Количество простых чисел: %d\n", result);
            } else {
                fprintf(stderr, "Ошибка подсчёта простых чисел\n");
            }
        } else {
            fprintf(stderr, "Команды: 1 a dx или 2 a b\n");
        }
    }
    return ferror(stdin) ? 1 : 0;
}
