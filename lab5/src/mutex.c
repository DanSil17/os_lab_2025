#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

#ifndef USE_MUTEX
#define USE_MUTEX 1
#endif

int common = 0;

pthread_mutex_t mut = PTHREAD_MUTEX_INITIALIZER;

void *do_one_thing(void *arg) {
    int *pnum_times = arg;

    for (int i = 0; i < 50; i++) {

#if USE_MUTEX
        pthread_mutex_lock(&mut);
#endif

        printf("doing one thing\n");

        int work = *pnum_times;

        printf("counter = %d\n", work);

        work++;

        usleep(1000);

        *pnum_times = work;

#if USE_MUTEX
        pthread_mutex_unlock(&mut);
#endif
    }

    return NULL;
}

void *do_another_thing(void *arg) {
    int *pnum_times = arg;

    for (int i = 0; i < 50; i++) {

#if USE_MUTEX
        pthread_mutex_lock(&mut);
#endif

        printf("doing another thing\n");

        int work = *pnum_times;

        printf("counter = %d\n", work);

        work++;

        usleep(1000);

        *pnum_times = work;

#if USE_MUTEX
        pthread_mutex_unlock(&mut);
#endif
    }

    return NULL;
}

int main(void) {
    pthread_t thread1, thread2;

    if (pthread_create(&thread1, NULL,
                       do_one_thing, &common) != 0) {
        return 1;
    }

    if (pthread_create(&thread2, NULL,
                       do_another_thing, &common) != 0) {
        return 1;
    }

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);

    printf("All done, counter = %d\n", common);

    pthread_mutex_destroy(&mut);

    return 0;
}