#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

// Два мьютекса (наши "ресурсы")
pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex2 = PTHREAD_MUTEX_INITIALIZER;

// Поток 1
void *thread1_func(void *arg) {
    printf("1: Пытаюсь захватить Мьютекс 1...\n");
    pthread_mutex_lock(&mutex1);
    printf("1: Захватил Мьютекс 1\n");

    // Небольшая задержка, чтобы Поток 2 успел захватить Мьютекс 2
    sleep(1);

    printf("1: Пытаюсь захватить Мьютекс 2...\n");
    pthread_mutex_lock(&mutex2); // ТУТ ПРОГРАММА ЗАВИСНЕТ
    printf("1: Захватил Мьютекс 2\n");

    // Этот код никогда не выполнится
    pthread_mutex_unlock(&mutex2);
    pthread_mutex_unlock(&mutex1);
    return NULL;
}

// Поток 2
void *thread2_func(void *arg) {
    printf("2: Пытаюсь захватить Мьютекс 2...\n");
    pthread_mutex_lock(&mutex2);
    printf("2: Захватил Мьютекс 2.\n");

    // Задержка
    sleep(1);

    printf("2: Пытаюсь захватить Мьютекс 1...\n");
    pthread_mutex_lock(&mutex1); // ТУТ ПРОГРАММА ЗАВИСНЕТ
    printf("2: Захватил Мьютекс 1.\n");

    // Этот код никогда не выполнится
    pthread_mutex_unlock(&mutex1);
    pthread_mutex_unlock(&mutex2);
    return NULL;
}

int main() {
    pthread_t thread1, thread2;

    pthread_create(&thread1, NULL, thread1_func, NULL);
    pthread_create(&thread2, NULL, thread2_func, NULL);

    // Ждем завершения потоков (которого не будет)
    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);

    return 0;
}