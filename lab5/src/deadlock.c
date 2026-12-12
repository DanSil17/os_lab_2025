#include <stdio.h>
#include <pthread.h>

// Два мьютекса
pthread_mutex_t first = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t second = PTHREAD_MUTEX_INITIALIZER;

// Барьер
pthread_barrier_t barrier;

void *Thread1(void *arg) {
    (void)arg;

    pthread_mutex_lock(&first);
    puts("Thread 1 locked first");

    pthread_barrier_wait(&barrier);

    puts("Thread 1 waits for second");
    pthread_mutex_lock(&second);

    pthread_mutex_unlock(&second);
    pthread_mutex_unlock(&first);

    return NULL;
}

void *Thread2(void *arg) {
    (void)arg;

    pthread_mutex_lock(&second);
    puts("Thread 2 locked second");

    pthread_barrier_wait(&barrier);

    puts("Thread 2 waits for first");
    pthread_mutex_lock(&first);

    pthread_mutex_unlock(&first);
    pthread_mutex_unlock(&second);

    return NULL;
}

int main(void) {
    pthread_t t1, t2;

    setbuf(stdout, NULL);

    if (pthread_barrier_init(&barrier, NULL, 2) != 0)
        return 1;

    if (pthread_create(&t1, NULL, Thread1, NULL) != 0)
        return 1;

    if (pthread_create(&t2, NULL, Thread2, NULL) != 0)
        return 1;

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    pthread_barrier_destroy(&barrier);

    pthread_mutex_destroy(&first);
    pthread_mutex_destroy(&second);

    return 0;
}