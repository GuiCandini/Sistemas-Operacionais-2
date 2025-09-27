// ex3.c
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <assert.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    int id;
    long *balances;
    pthread_mutex_t *locks;
    int n;
    int transfers;
    int use_locks;
} WorkerArg;

long total_initial = 0;
volatile long progress = 0;
pthread_mutex_t progress_mtx = PTHREAD_MUTEX_INITIALIZER;

void transfer(int from, int to, long amount, long *balances, pthread_mutex_t *locks, int use_locks) {
    if (use_locks) {
        if (from < to) {
            pthread_mutex_lock(&locks[from]);
            pthread_mutex_lock(&locks[to]);
        } else if (from > to) {
            pthread_mutex_lock(&locks[to]);
            pthread_mutex_lock(&locks[from]);
        } else {
            pthread_mutex_lock(&locks[from]);
        }
    }
    balances[from] -= amount;
    balances[to] += amount;
    if (use_locks) {
        if (from != to) {
            pthread_mutex_unlock(&locks[from]);
            pthread_mutex_unlock(&locks[to]);
        } else pthread_mutex_unlock(&locks[from]);
    }
}

void *worker(void *arg) {
    WorkerArg *wa = (WorkerArg *)arg;
    int n = wa->n;
    for (int i = 0; i < wa->transfers; ++i) {
        int a = rand() % n;
        int b = rand() % n;
        long amount = rand() % 100;
        transfer(a,b,amount, wa->balances, wa->locks, wa->use_locks);
        // update progress
        pthread_mutex_lock(&progress_mtx);
        progress++;
        pthread_mutex_unlock(&progress_mtx);
        // small sleep to increase chance of race in no-lock mode
        usleep(100);
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc < 5) {
        printf("Usage: %s <num_contas> <num_threads> <transfers_por_thread> <modo>\nmodo:1=com travas,0=sem travas\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    int t = atoi(argv[2]);
    int transfers = atoi(argv[3]);
    int use_locks = atoi(argv[4]);

    srand(time(NULL));

    long *balances = malloc(sizeof(long)*n);
    pthread_mutex_t *locks = malloc(sizeof(pthread_mutex_t)*n);
    for (int i=0;i<n;i++) {
        balances[i] = 1000; // saldo inicial
        total_initial += balances[i];
        pthread_mutex_init(&locks[i], NULL);
    }

    pthread_t *threads = malloc(sizeof(pthread_t)*t);
    WorkerArg *args = malloc(sizeof(WorkerArg)*t);

    for (int i=0;i<t;i++) {
        args[i].id = i;
        args[i].balances = balances;
        args[i].locks = locks;
        args[i].n = n;
        args[i].transfers = transfers;
        args[i].use_locks = use_locks;
        pthread_create(&threads[i], NULL, worker, &args[i]);
    }

    for (int i=0;i<t;i++) pthread_join(threads[i], NULL);

    long total_final = 0;
    for (int i=0;i<n;i++) total_final += balances[i];

    printf("Total inicial: %ld, Total final: %ld\n", total_initial, total_final);
    assert(total_initial == total_final && "A soma total não se manteve! (condição de corrida detectada)");
    printf("Assert passou — soma global constante.\n");

    // cleanup
    for (int i=0;i<n;i++) pthread_mutex_destroy(&locks[i]);
    free(balances); free(locks); free(threads); free(args);
    return 0;
}
