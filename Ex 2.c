#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <semaphore.h>
#include <time.h>

#define BUFFER_SIZE 5
#define NUM_PRODUTORES 2
#define NUM_CONSUMIDORES 2
#define NUM_ITENS 20  // total de itens a produzir

int buffer[BUFFER_SIZE];
int in = 0, out = 0;

pthread_mutex_t mutex;
sem_t empty, full;

int produzidos = 0;
int consumidos = 0;

void *produtor(void *arg) {
    int id = *(int *)arg;
    while (1) {
        int item = rand() % 100;
        usleep((rand() % 300 + 100) * 1000);

        pthread_mutex_lock(&mutex);
        if (produzidos >= NUM_ITENS) {
            pthread_mutex_unlock(&mutex);
            break;
        }
        produzidos++;
        pthread_mutex_unlock(&mutex);

        sem_wait(&empty);
        pthread_mutex_lock(&mutex);
        buffer[in] = item;
        printf("[Produtor %d] Produziu %d na posicao %d\n", id, item, in);
        in = (in + 1) % BUFFER_SIZE;
        pthread_mutex_unlock(&mutex);
        sem_post(&full);
    }
    pthread_exit(NULL);
}

void *consumidor(void *arg) {
    int id = *(int *)arg;
    while (1) {
        sem_wait(&full);
        pthread_mutex_lock(&mutex);
        if (consumidos >= NUM_ITENS) {
            pthread_mutex_unlock(&mutex);
            sem_post(&full); // devolve sinal para não travar outros
            break;
        }
        int item = buffer[out];
        out = (out + 1) % BUFFER_SIZE;
        consumidos++;
        printf("    [Consumidor %d] Consumiu %d\n", id, item);
        pthread_mutex_unlock(&mutex);
        sem_post(&empty);
        usleep((rand() % 400 + 100) * 1000);
    }
    pthread_exit(NULL);
}

int main() {
    srand(time(NULL));
    pthread_t prod[NUM_PRODUTORES], cons[NUM_CONSUMIDORES];
    int idP[NUM_PRODUTORES], idC[NUM_CONSUMIDORES];

    pthread_mutex_init(&mutex, NULL);
    sem_init(&empty, 0, BUFFER_SIZE);
    sem_init(&full, 0, 0);

    for (int i = 0; i < NUM_PRODUTORES; i++) {
        idP[i] = i;
        pthread_create(&prod[i], NULL, produtor, &idP[i]);
    }
    for (int i = 0; i < NUM_CONSUMIDORES; i++) {
        idC[i] = i;
        pthread_create(&cons[i], NULL, consumidor, &idC[i]);
    }

    for (int i = 0; i < NUM_PRODUTORES; i++) pthread_join(prod[i], NULL);
    for (int i = 0; i < NUM_CONSUMIDORES; i++) pthread_join(cons[i], NULL);

    pthread_mutex_destroy(&mutex);
    sem_destroy(&empty);
    sem_destroy(&full);

    printf("\n=== Estatísticas ===\n");
    printf("Itens produzidos: %d\n", produzidos);
    printf("Itens consumidos: %d\n", consumidos);
    return 0;
}
