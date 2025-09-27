#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

int Nlocks;
pthread_mutex_t *locks;
volatile long progresso = 0;
pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
volatile int parar = 0;

long agora(){ return time(NULL); }

void *trabalhador_deadlock(void *arg) {
    int id = (long)arg;
    srand(time(NULL) ^ id);
    while (!parar) {
        int a = rand()%Nlocks;
        int b = (a + 1 + rand()%(Nlocks-1))%Nlocks;
        if (rand()%2) {
            pthread_mutex_lock(&locks[a]);
            sleep(1);
            pthread_mutex_lock(&locks[b]);
        } else {
            pthread_mutex_lock(&locks[b]);
            sleep(1);
            pthread_mutex_lock(&locks[a]);
        }
        pthread_mutex_lock(&mtx);
        progresso++;
        pthread_mutex_unlock(&mtx);
        pthread_mutex_unlock(&locks[a]);
        pthread_mutex_unlock(&locks[b]);
        usleep(100000);
    }
    return NULL;
}

void *vigia(void *arg) {
    int t = (int)(long)arg;
    long ultimo = progresso;
    while (!parar) {
        sleep(t);
        long atual;
        pthread_mutex_lock(&mtx);
        atual = progresso;
        pthread_mutex_unlock(&mtx);
        if (atual == ultimo) {
            printf("[vigia] Sem progresso em %d segundos. Deadlock suspeito.\n", t);
            for (int i=0;i<Nlocks;i++) {
                if (pthread_mutex_trylock(&locks[i]) == 0) {
                    pthread_mutex_unlock(&locks[i]);
                } else {
                    printf("  - Recurso %d parece travado.\n", i);
                }
            }
            parar = 1;
            break;
        } else ultimo = atual;
    }
    return NULL;
}

void *trabalhador_corrigido(void *arg) {
    int id = (long)arg;
    while (!parar) {
        int a = rand()%Nlocks;
        int b = (a + 1 + rand()%(Nlocks-1))%Nlocks;
        int primeiro = a < b ? a : b;
        int segundo = a < b ? b : a;
        pthread_mutex_lock(&locks[primeiro]);
        pthread_mutex_lock(&locks[segundo]);
        pthread_mutex_lock(&mtx);
        progresso++;
        pthread_mutex_unlock(&mtx);
        pthread_mutex_unlock(&locks[segundo]);
        pthread_mutex_unlock(&locks[primeiro]);
        usleep(100000);
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc<4) { printf("Uso: %s <threads> <recursos> <timeout>\n", argv[0]); return 1; }
    int T = atoi(argv[1]);
    Nlocks = atoi(argv[2]);
    int timeout = atoi(argv[3]);

    locks = malloc(sizeof(pthread_mutex_t)*Nlocks);
    for (int i=0;i<Nlocks;i++) pthread_mutex_init(&locks[i], NULL);

    pthread_t *ts = malloc(sizeof(pthread_t)*T);
    pthread_t wd;

    printf("=== Execução com deadlock intencional ===\n");
    progresso = 0; parar = 0;
    for (int i=0;i<T;i++) pthread_create(&ts[i], NULL, trabalhador_deadlock, (void*)(long)i);
    pthread_create(&wd, NULL, vigia, (void*)(long)timeout);
    pthread_join(wd, NULL);
    for (int i=0;i<T;i++) pthread_join(ts[i], NULL);
    printf("Progresso final (modo com deadlock): %ld\n", progresso);

    for (int i=0;i<Nlocks;i++) { pthread_mutex_destroy(&locks[i]); pthread_mutex_init(&locks[i], NULL); }

    printf("\n=== Execução corrigida ===\n");
    progresso = 0; parar = 0;
    for (int i=0;i<T;i++) pthread_create(&ts[i], NULL, trabalhador_corrigido, (void*)(long)i);
    pthread_create(&wd, NULL, vigia, (void*)(long)(timeout+2));
    pthread_join(wd, NULL);
    parar = 1;
    for (int i=0;i<T;i++) pthread_join(ts[i], NULL);
    printf("Progresso final (modo corrigido): %ld\n", progresso);

    for (int i=0;i<Nlocks;i++) pthread_mutex_destroy(&locks[i]);
    free(locks); free(ts);
    return 0;
}
