#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <getopt.h>
#include <stdbool.h>

// Глобальные переменные (общие для всех потоков)
long long result = 1; 
int mod = 0;
pthread_mutex_t mutex; // Наш мьютекс

// Структура для передачи аргументов в поток
struct ThreadArgs {
    int thread_id;
    int pnum;
    int k;
};

// Функция, которую выполняет каждый поток
void *ThreadFactorial(void *args) {
    struct ThreadArgs *t_args = (struct ThreadArgs *)args;
    
    // Каждый поток считает факториал для чисел в диапазоне:
    // [thread_id + 1, thread_id + 1 + pnum, thread_id + 1 + 2*pnum, ...] до k
    long long local_result = 1;
    
    for (int i = t_args->thread_id + 1; i <= t_args->k; i += t_args->pnum) {
        local_result = (local_result * i) % mod;
    }

    // КРИТИЧЕСКАЯ СЕКЦИЯ: обновляем общий результат
    pthread_mutex_lock(&mutex);
    
    result = (result * local_result) % mod;
    
    pthread_mutex_unlock(&mutex);

    return NULL;
}

int main(int argc, char **argv) {
    int k = 0;
    int pnum = 0;

    // Разбор аргументов командной строки
    while (true) {
        static struct option options[] = {
            {"k", required_argument, 0, 'k'},
            {"pnum", required_argument, 0, 'p'},
            {"mod", required_argument, 0, 'm'},
            {0, 0, 0, 0}
        };

        int option_index = 0;
        int c = getopt_long(argc, argv, "k:p:m:", options, &option_index);

        if (c == -1) break;

        switch (c) {
            case 'k': k = atoi(optarg); break;
            case 'p': pnum = atoi(optarg); break;
            case 'm': mod = atoi(optarg); break;
            default: 
                printf("Usage: %s -k <num> --pnum=<num> --mod=<num>\n", argv[0]);
                return 1;
        }
    }

    if (k <= 0 || pnum <= 0 || mod <= 0) {
        printf("All parameters must be positive numbers.\n");
        return 1;
    }

    // Если потоков больше, чем чисел, ограничиваем количество потоков
    if (pnum > k) pnum = k;

    // Инициализация мьютекса
    pthread_mutex_init(&mutex, NULL);

    pthread_t threads[pnum];
    struct ThreadArgs args[pnum];

    // Создаем потоки
    for (int i = 0; i < pnum; i++) {
        args[i].thread_id = i;
        args[i].pnum = pnum;
        args[i].k = k;

        if (pthread_create(&threads[i], NULL, ThreadFactorial, (void *)&args[i]) != 0) {
            printf("Error: pthread_create failed!\n");
            return 1;
        }
    }

    // Ждем завершения всех потоков
    for (int i = 0; i < pnum; i++) {
        pthread_join(threads[i], NULL);
    }

    // Уничтожаем мьютекс
    pthread_mutex_destroy(&mutex);

    printf("Result: %lld\n", result);

    return 0;
}