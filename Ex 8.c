// ex8.c
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

int BUF;
int *buffer;
int in=0,out=0;

pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
sem_t empty, full;

int produtores_done = 0;
pthread_mutex_t prod_done_m = PTHREAD_MUTEX_INITIALIZER;

int total_items;

void log_occupacao() {
    pthread_mutex_lock(&m);
    int occ = (in - out + BUF) % BUF;
    pthread_mutex_unlock(&m);
    printf("[occup] ocupacao=%d/%d\n", occ, BUF);
}

void *produtor(void *arg) {
    int id = (long)arg;
    int produced = 0;
    while (1) {
        // burst: produzir 1..5 itens rapidamente
        int burst = 1 + rand()%5;
        for (int i=0;i<burst;i++) {
            pthread_mutex_lock(&prod_done_m);
            if (produced >= total_items) { pthread_mutex_unlock(&prod_done_m); goto end; }
            produced++;
            pthread_mutex_unlock(&prod_done_m);

            sem_wait(&empty);
            pthread_mutex_lock(&m);
            int item = rand()%1000;
            buffer[in] = item;
            in = (in+1)%BUF;
            printf("[P%d] push %d\n", id, item);
            pthread_mutex_unlock(&m);
            sem_post(&full);
        }
        // idle period
        usleep(200000 + rand()%500000);
        if (rand()%5==0) log_occupacao();
    }
end:
    pthread_mutex_lock(&prod_done_m);
    produtores_done++;
    pthread_mutex_unlock(&prod_done_m);
    return NULL;
}

void *consumidor(void *arg) {
    int id = (long)arg;
    while (1) {
        // stop condition: when all producers done and buffer empty
        pthread_mutex_lock(&prod_done_m);
        int done = produtores_done;
        pthread_mutex_unlock(&prod_done_m);

        sem_wait(&full);
        pthread_mutex_lock(&m);
        int occ = (in - out + BUF) % BUF;
        if (done && occ==0) {
            // put back signal and break
            pthread_mutex_unlock(&m);
            sem_post(&full);
            break;
        }
        int item = buffer[out];
        out = (out+1)%BUF;
        printf("   [C%d] pop %d\n", id, item);
        pthread_mutex_unlock(&m);
        sem_post(&empty);
        usleep(150000 + rand()%200000);
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc<5) { printf("Usage: %s <buf> <P> <C> <total_items>\n", argv[0]); return 1; }
    BUF = atoi(argv[1]);
    int P = atoi(argv[2]);
    int C = atoi(argv[3]);
    total_items = atoi(argv[4]);

    buffer = malloc(sizeof(int)*BUF);
    sem_init(&empty,0,BUF);
    sem_init(&full,0,0);
    srand(time(NULL));

    pthread_t *ps = malloc(sizeof(pthread_t)*P);
    pthread_t *cs = malloc(sizeof(pthread_t)*C);
    for (int i=0;i<P;i++) pthread_create(&ps[i], NULL, produtor, (void*)(long)i);
    for (int i=0;i<C;i++) pthread_create(&cs[i], NULL, consumidor, (void*)(long)i);

    for (int i=0;i<P;i++) pthread_join(ps[i], NULL);
    // wait until buffer drained
    while (1) {
        pthread_mutex_lock(&m);
        int occ = (in - out + BUF)%BUF;
        pthread_mutex_unlock(&m);
        if (occ == 0) break;
        sleep(1);
    }
    // wake consumers up to finish
    for (int i=0;i<C;i++) sem_post(&full);

    for (int i=0;i<C;i++) pthread_join(cs[i], NULL);

    printf("Execução completa. Registro de ocupação foi impresso durante execução.\n");
    free(buffer); free(ps); free(cs);
    sem_destroy(&empty); sem_destroy(&full);
    return 0;
}
