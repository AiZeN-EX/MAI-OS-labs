#include <dlfcn.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

typedef float (*Derivative)(float, float);
typedef int (*PrimeCount)(int, int);

int main(void) {
    int version = 1;
    char line[256], command[16], extra;
    float a, dx;
    int left, right, offset;

    while (1) {
        void *library = dlopen(version == 1 ? "./lib1.so" : "./lib2.so", RTLD_NOW);
        if (library == NULL) {
            fprintf(stderr, "Ошибка загрузки: %s\n", dlerror());
            return 1;
        }
        dlerror();
        Derivative derivative = (Derivative)dlsym(library, "cos_derivative");
        const char *error = dlerror();
        if (error != NULL) {
            fprintf(stderr, "Ошибка поиска функции: %s\n", error);
            dlclose(library);
            return 1;
        }
        PrimeCount prime_count = (PrimeCount)dlsym(library, "prime_count");
        error = dlerror();
        if (error != NULL) {
            fprintf(stderr, "Ошибка поиска функции: %s\n", error);
            dlclose(library);
            return 1;
        }
        printf("Реализация: %d\n", version);
        int change = 0;
        while (fgets(line, sizeof(line), stdin)) {
            if (sscanf(line, "%15s%n", command, &offset) != 1) {
                continue;
            }
            if (strcmp(command, "0") == 0 && sscanf(line + offset, " %c", &extra) != 1) {
                change = 1;
                break;
            } else if (strcmp(command, "1") == 0 &&
                       sscanf(line + offset, "%f %f %c", &a, &dx, &extra) == 2) {
                float result = derivative(a, dx);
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
                fprintf(stderr, "Команды: 0, 1 a dx или 2 a b\n");
            }
        }
        if (dlclose(library) != 0) {
            fprintf(stderr, "Ошибка закрытия: %s\n", dlerror());
            return 1;
        }
        if (!change) {
            return ferror(stdin) ? 1 : 0;
        }
        version = 3 - version;
    }
}
