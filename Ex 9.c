#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

int K, equipes, rodadas;
pthread_barrier_t barreira;
volatile int concluidas = 0;
pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;

typedef struct { int equipe; int membro; } Arg;

void *corredor(void *a) {
    Arg *ag = (Arg*)a;
    for (int r=0;r<rodadas;r++) {
        usleep(50000 + (rand()%100000));
        pthread_barrier_wait(&barreira);
        if (ag->membro == 0) {
            pthread_mutex_lock(&mtx);
            concluidas++;
            pthread_mutex_unlock(&mtx);
        }
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc<4) { printf("Uso: %s <K> <equipes> <rodadas>\n", argv[0]); return 1; }
    K = atoi(argv[1]); equipes = atoi(argv[2]); rodadas = atoi(argv[3]);
    srand(time(NULL));

    pthread_barrier_init(&barreira, NULL, K*equipes);

    int total = K*equipes;
    pthread_t *t = malloc(sizeof(pthread_t)*total);
    Arg *args = malloc(sizeof(Arg)*total);

    for (int i=0;i<equipes;i++) {
        for (int j=0;j<K;j++) {
            int idx = i*K + j;
            args[idx].equipe = i;
            args[idx].membro = j;
            pthread_create(&t[idx], NULL, corredor, &args[idx]);
        }
    }

    struct timespec ini, fim;
    clock_gettime(CLOCK_MONOTONIC, &ini);
    for (int i=0;i<total;i++) pthread_join(t[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &fim);

    double tempo = (fim.tv_sec - ini.tv_sec) + (fim.tv_nsec-ini.tv_nsec)/1e9;
    double por_min = (concluidas / tempo) * 60.0;
    printf("Rodadas concluídas: %d\n", concluidas);
    printf("Tempo total: %.2fs => %.2f rodadas/minuto\n", tempo, por_min);

    pthread_barrier_destroy(&barreira);
    free(t); free(args);
    return 0;
}
