#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX_N 11
#define MAX_THREADS 1024

typedef struct {
    unsigned long long begin, end;
    long long sum;
} Task;

int matrix[MAX_N][MAX_N], n;
unsigned long long fact[MAX_N + 1];
Task tasks[MAX_THREADS];
pthread_t threads[MAX_THREADS];

void permutation_at(int *p, unsigned long long rank) {
    int available[MAX_N];
    for (int i = 0; i < n; i++) available[i] = i;
    for (int i = 0; i < n; i++) {
        int k = rank / fact[n - i - 1];
        rank %= fact[n - i - 1];
        p[i] = available[k];
        for (int j = k; j < n - i - 1; j++) available[j] = available[j + 1];
    }
}

void next_permutation(int *p, int *sign) {
    int i = n - 2;
    while (i >= 0 && p[i] >= p[i + 1]) i--;
    if (i < 0) return;
    int j = n - 1;
    while (p[j] <= p[i]) j--;
    int t = p[i];
    p[i] = p[j];
    p[j] = t;
    int swaps = 1;
    for (int l = i + 1, r = n - 1; l < r; l++, r--) {
        t = p[l];
        p[l] = p[r];
        p[r] = t;
        swaps++;
    }
    if (swaps % 2) *sign = -*sign;
}

void *calculate(void *arg) {
    Task *task = arg;
    if (task->begin == task->end) return NULL;
    int p[MAX_N], sign = 1;
    permutation_at(p, task->begin);
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (p[i] > p[j]) sign = -sign;
    for (unsigned long long rank = task->begin; rank < task->end; rank++) {
        long long product = 1;
        for (int i = 0; i < n; i++) product *= matrix[i][p[i]];
        task->sum += sign * product;
        if (rank + 1 < task->end) next_permutation(p, &sign);
    }
    return NULL;
}

double time_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1000000.0;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Использование: ./lab2 РАЗМЕР ПОТОКИ < matrix.txt\n");
        return 1;
    }
    n = atoi(argv[1]);
    int count = atoi(argv[2]);
    if (n < 1 || n > MAX_N || count < 1 || count > MAX_THREADS) {
        fprintf(stderr, "Некорректные аргументы. Размер: 1..11, потоки: 1..1024\n");
        return 1;
    }
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (scanf("%d", &matrix[i][j]) != 1 ||
                matrix[i][j] < -9 || matrix[i][j] > 9) {
                fprintf(stderr, "Ошибка ввода матрицы\n");
                return 1;
            }

    fact[0] = 1;
    for (int i = 1; i <= n; i++) fact[i] = fact[i - 1] * i;

    Task serial = {0, fact[n], 0};
    double start = time_ms();
    calculate(&serial);
    double serial_ms = time_ms() - start;

    start = time_ms();
    for (int i = 0; i < count; i++) {
        tasks[i].begin = fact[n] * i / count;
        tasks[i].end = fact[n] * (i + 1) / count;
    }
    int created = 0;
    for (int i = 1; i < count; i++) {
        if (pthread_create(&threads[i], NULL, calculate, &tasks[i]) != 0) break;
        created++;
    }
    if (created == count - 1) calculate(&tasks[0]);
    for (int i = 1; i <= created; i++) pthread_join(threads[i], NULL);
    if (created != count - 1) {
        fprintf(stderr, "Не удалось создать необходимое количество потоков\n");
        return 1;
    }

    long long parallel = 0;
    for (int i = 0; i < count; i++) parallel += tasks[i].sum;
    double parallel_ms = time_ms() - start;
    if (parallel_ms <= 0 || serial.sum != parallel) {
        fprintf(stderr, "Ошибка замера времени или вычисления\n");
        return 1;
    }

    printf("Размер матрицы: %d\n", n);
    printf("Количество потоков: %d\n", count);
    printf("Последовательный определитель: %lld\n", serial.sum);
    printf("Параллельный определитель: %lld\n", parallel);
    printf("Время последовательной версии (мс): %.3f\n", serial_ms);
    printf("Время параллельной версии (мс): %.3f\n", parallel_ms);
    printf("Ускорение: %.3f\n", serial_ms / parallel_ms);
    printf("Эффективность: %.3f\n", serial_ms / parallel_ms / count);
    return 0;
}
