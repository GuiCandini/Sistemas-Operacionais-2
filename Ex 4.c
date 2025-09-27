// ex4.c
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

typedef struct {
    int *data;
    int capacity;
    int head, tail, count;
    pthread_mutex_t m;
    pthread_cond_t not_empty, not_full;
} Queue;

Queue *queue_create(int cap) {
    Queue *q = malloc(sizeof(Queue));
    q->data = malloc(sizeof(int)*cap);
    q->capacity = cap;
    q->head = q->tail = q->count = 0;
    pthread_mutex_init(&q->m, NULL);
    pthread_cond_init(&q->not_empty, NULL);
    pthread_cond_init(&q->not_full, NULL);
    return q;
}
void queue_push(Queue *q, int v) {
    pthread_mutex_lock(&q->m);
    while (q->count == q->capacity) pthread_cond_wait(&q->not_full, &q->m);
    q->data[q->tail++] = v; if (q->tail==q->capacity) q->tail=0;
    q->count++;
    pthread_cond_signal(&q->not_empty);
    pthread_mutex_unlock(&q->m);
}
int queue_pop(Queue *q) {
    pthread_mutex_lock(&q->m);
    while (q->count == 0) pthread_cond_wait(&q->not_empty, &q->m);
    int v = q->data[q->head++]; if (q->head==q->capacity) q->head=0;
    q->count--;
    pthread_cond_signal(&q->not_full);
    pthread_mutex_unlock(&q->m);
    return v;
}
void queue_destroy(Queue *q) {
    pthread_mutex_destroy(&q->m);
    pthread_cond_destroy(&q->not_empty);
    pthread_cond_destroy(&q->not_full);
    free(q->data); free(q);
}

int N;
Queue *q1, *q2;

void *captura(void *arg) {
    for (int i=0;i<N;i++) {
        usleep(100000);
        printf("[captura] gerou %d\n", i);
        queue_push(q1, i);
    }
    // poison pill: -1
    queue_push(q1, -1);
    return NULL;
}
void *processamento(void *arg) {
    while (1) {
        int v = queue_pop(q1);
        if (v == -1) {
            // forward poison pill
            queue_push(q2, -1);
            break;
        }
        // processa
        usleep(150000);
        int processed = v * 2;
        printf("  [proc] processou %d -> %d\n", v, processed);
        queue_push(q2, processed);
    }
    return NULL;
}
void *gravacao(void *arg) {
    while (1) {
        int v = queue_pop(q2);
        if (v == -1) break;
        // grava (simulado)
        usleep(120000);
        printf("    [grava] gravou %d\n", v);
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc<3) { printf("Usage: %s <N_itens> <tamanho_fila>\n", argv[0]); return 1;}
    N = atoi(argv[1]);
    int cap = atoi(argv[2]);

    q1 = queue_create(cap);
    q2 = queue_create(cap);

    pthread_t tcap, tproc, tgrav;
    pthread_create(&tcap, NULL, captura, NULL);
    pthread_create(&tproc, NULL, processamento, NULL);
    pthread_create(&tgrav, NULL, gravacao, NULL);

    pthread_join(tcap, NULL);
    pthread_join(tproc, NULL);
    pthread_join(tgrav, NULL);

    queue_destroy(q1); queue_destroy(q2);
    printf("Finalizado sem deadlock e sem perda de itens.\n");
    return 0;
}
