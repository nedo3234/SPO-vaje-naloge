#define _GNU_SOURCE
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define P       1000000LL
#define PS_MAX  1000000000LL
#define MEJNIK  100000000LL

long long Zs = 0, Ps = 0;
pthread_mutex_t count_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t count_cv = PTHREAD_COND_INITIALIZER;

void *piCalc(void *arg) {
    unsigned int seed = (unsigned int)time(NULL) ^ (unsigned int)(size_t)arg * 2654435761u;

    while(1) {
        pthread_mutex_lock(&count_mutex);
        if(Ps >= PS_MAX) {
            pthread_mutex_unlock(&count_mutex);
            break;
        }
        pthread_mutex_unlock(&count_mutex);

        long long z = 0;
        for (long long i = 0; i < P; i++) {
            double x = ((double)rand_r(&seed) / RAND_MAX) * M_PI;
            double y = ((double)rand_r(&seed) / RAND_MAX);
            if(y < sin(x))
                z++;
        }

        pthread_mutex_lock(&count_mutex);
        long long staro = Ps;
        Ps += P;
        Zs += z;
        if(staro / MEJNIK != Ps / MEJNIK)
            pthread_cond_signal(&count_cv);
        pthread_mutex_unlock(&count_mutex);
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    if(argc < 2) {
        fprintf(stderr, "Uporaba: %s N\n", argv[0]);
        return 1;
    }

    int N = atoi(argv[1]);
    if (N < 1) {
        fprintf(stderr, "N mora biti >= 1.\n");
        return 1;
    }

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    pthread_t id[N];
    for(int i=0; i < N; i++)
        pthread_create(&id[i], NULL, piCalc, (void *)(size_t)(i+1));

    long long naslednji = MEJNIK;
    while(naslednji <= PS_MAX) {
        pthread_mutex_lock(&count_mutex);
        while(Ps < naslednji)
            pthread_cond_wait(&count_cv, &count_mutex);
        double priblizek = M_PI * (double)Zs / (double)Ps;
        long long ps = Ps;
        pthread_mutex_unlock(&count_mutex);

        printf("Poskusov: %lld, priblizek: %.6f, napaka: %.6f\n", ps, priblizek, priblizek - 2.0);
        naslednji += MEJNIK;
    }

    for(int i=0; i < N; i++)
        pthread_join(id[i], NULL);

    clock_gettime(CLOCK_MONOTONIC, &end);

    double priblizek = M_PI * (double)Zs / (double)Ps;
    double elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) * 1e-9;

    printf("Koncni priblizek: %.6f (tocno: 2), napaka: %.6f\n", priblizek, priblizek - 2.0);
    printf("Porabljen cas: %.6f sekund\n", elapsed);
    return 0;
}