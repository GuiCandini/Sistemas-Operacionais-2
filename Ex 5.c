// ex5.c
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

typedef struct Task {
    long n;
    struct Task *next;
} Task;

typedef struct {
    Task *head, *tail;
    pthread_mutex_t m;
    pthread_cond_t not_empty;
    int closed;
} Queue;

Queue *q;

Queue *queue_create() {
    Queue *qq = malloc(sizeof(Queue));
    qq->head = qq->tail = NULL;
    pthread_mutex_init(&qq->m, NULL);
    pthread_cond_init(&qq->not_empty, NULL);
    qq->closed = 0;
    return qq;
}
void queue_push(Queue *qq, long n) {
    Task *t = malloc(sizeof(Task));
    t->n = n; t->next = NULL;
    pthread_mutex_lock(&qq->m);
    if (qq->tail) qq->tail->next = t; else qq->head = t;
    qq->tail = t;
    pthread_cond_signal(&qq->not_empty);
    pthread_mutex_unlock(&qq->m);
}
Task *queue_pop(Queue *qq) {
    pthread_mutex_lock(&qq->m);
    while (qq->head == NULL && !qq->closed) pthread_cond_wait(&qq->not_empty, &qq->m);
    if (qq->head == NULL && qq->closed) { pthread_mutex_unlock(&qq->m); return NULL; }
    Task *t = qq->head; qq->head = t->next; if (qq->head==NULL) qq->tail=NULL;
    pthread_mutex_unlock(&qq->m);
    return t;
}
void queue_close(Queue *qq) {
    pthread_mutex_lock(&qq->m);
    qq->closed = 1;
    pthread_cond_broadcast(&qq->not_empty);
    pthread_mutex_unlock(&qq->m);
}

int is_prime(long x) {
    if (x < 2) return 0;
    for (long i=2;i*i<=x;i++) if (x % i == 0) return 0;
    return 1;
}

void *worker(void *arg) {
    while (1) {
        Task *t = queue_pop(q);
        if (!t) break;
        int prime = is_prime(t->n);
        printf("[thread %ld] %ld -> %s\n", (long)pthread_self(), t->n, prime ? "PRIME":"not");
        free(t);
    }
    return NULL;
}

int main(int argc, char **argv) {
    if (argc<2) { printf("Usage: %s <num_threads>\n", argv[0]); return 1; }
    int nthreads = atoi(argv[1]);
    q = queue_create();

    pthread_t *threads = malloc(sizeof(pthread_t)*nthreads);
    for (int i=0;i<nthreads;i++) pthread_create(&threads[i], NULL, worker, NULL);

    long x;
    while (scanf("%ld", &x) == 1) queue_push(q, x);

    queue_close(q);
    for (int i=0;i<nthreads;i++) pthread_join(threads[i], NULL);

    printf("Pool finalizado. Nenhuma tarefa perdida.\n");
    return 0;
}
