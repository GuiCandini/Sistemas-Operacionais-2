// ex7.c
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <unistd.h>

int N;
int modo;
pthread_mutex_t *forks;
sem_t room;

typedef struct {
    int id;
    int meals;
    long max_wait_ms;
} Philos;

Philos *ps;

long now_ms() {
    struct timespec t; clock_gettime(CLOCK_REALTIME, &t);
    return t.tv_sec*1000 + t.tv_nsec/1000000;
}

void think() { usleep(100000 + rand()%200000); }
void eat() { usleep(100000 + rand()%200000); }

void *philosopher(void *arg) {
    Philos *p = (Philos*)arg;
    int id = p->id;
    int left = id;
    int right = (id+1)%N;
    while (1) {
        think();
        long t_start = now_ms();
        if (modo == 0) {
            // ordem global: pegar menor índice primeiro
            int first = left < right ? left : right;
            int second = left < right ? right : left;
            pthread_mutex_lock(&forks[first]);
            pthread_mutex_lock(&forks[second]);
        } else {
            // semáforo limitar N-1
            sem_wait(&room);
            pthread_mutex_lock(&forks[left]);
            pthread_mutex_lock(&forks[right]);
        }
        long waited = now_ms() - t_start;
        if (waited > p->max_wait_ms) p->max_wait_ms = waited;
        // eat
        eat();
        p->meals++;
        pthread_mutex_unlock(&forks[left]);
        pthread_mutex_unlock(&forks[right]);
        if (modo == 1) sem_post(&room);
        // check termination by global flag via meals or time (handled by main cancelling)
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc<4) { printf("Usage: %s <N> <tempo_sec> <modo>\nmodo:0=ordem global,1=semaforo\n", argv[0]); return 1;}
    N = atoi(argv[1]);
    int tempo = atoi(argv[2]);
    modo = atoi(argv[3]);

    srand(time(NULL));
    forks = malloc(sizeof(pthread_mutex_t)*N);
    for (int i=0;i<N;i++) pthread_mutex_init(&forks[i], NULL);
    if (modo==1) sem_init(&room,0,N-1);

    ps = malloc(sizeof(Philos)*N);
    pthread_t *threads = malloc(sizeof(pthread_t)*N);
    for (int i=0;i<N;i++) { ps[i].id = i; ps[i].meals = 0; ps[i].max_wait_ms = 0; pthread_create(&threads[i], NULL, philosopher, &ps[i]); }

    sleep(tempo);
    // request threads to stop: cancel them
    for (int i=0;i<N;i++) pthread_cancel(threads[i]);
    for (int i=0;i<N;i++) pthread_join(threads[i], NULL);

    printf("Resultados:\n");
    for (int i=0;i<N;i++) printf("Filosofo %d: refeições=%d, maior espera(ms)=%ld\n", i, ps[i].meals, ps[i].max_wait_ms);

    for (int i=0;i<N;i++) pthread_mutex_destroy(&forks[i]);
    if (modo==1) sem_destroy(&room);
    free(forks); free(ps); free(threads);
    return 0;
}
