// ex6.c
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

typedef struct {
    int id, P;
    long *arr;
    size_t start, end;
    long partial_sum;
    int *local_hist;
    int hist_size;
} Arg;

void *worker(void *a) {
    Arg *arg = (Arg*)a;
    long s = 0;
    for (size_t i=arg->start;i<arg->end;i++) {
        s += arg->arr[i];
        int v = arg->arr[i];
        if (v >= 0 && v < arg->hist_size) arg->local_hist[v]++;
    }
    arg->partial_sum = s;
    return NULL;
}

int main(int argc, char **argv) {
    if (argc<4) { printf("Usage: %s <file> <P> <hist_size>\n", argv[0]); return 1; }
    char *filename = argv[1];
    int P = atoi(argv[2]);
    int hist_size = atoi(argv[3]);

    FILE *f = fopen(filename,"r");
    if (!f) { perror("fopen"); return 1; }

    // read all numbers into dynamic array
    long *arr = NULL; size_t cap=0, n=0;
    while (1) {
        long v;
        if (fscanf(f,"%ld",&v) != 1) break;
        if (n==cap) { cap = cap?cap*2:1024; arr = realloc(arr, sizeof(long)*cap); }
        arr[n++] = v;
    }
    fclose(f);
    if (n==0) { printf("Arquivo vazio\n"); return 1; }

    Arg *args = malloc(sizeof(Arg)*P);
    pthread_t *threads = malloc(sizeof(pthread_t)*P);

    int **local_hists = malloc(sizeof(int*)*P);
    for (int i=0;i<P;i++) {
        local_hists[i] = calloc(hist_size, sizeof(int));
        args[i].id = i;
        args[i].P = P;
        args[i].arr = arr;
        args[i].hist_size = hist_size;
        args[i].start = (n*i)/P;
        args[i].end = (n*(i+1))/P;
        args[i].local_hist = local_hists[i];
        args[i].partial_sum = 0;
    }

    clock_t t0 = clock();
    for (int i=0;i<P;i++) pthread_create(&threads[i], NULL, worker, &args[i]);
    for (int i=0;i<P;i++) pthread_join(threads[i], NULL);
    clock_t t1 = clock();

    long total = 0;
    int *hist = calloc(hist_size, sizeof(int));
    for (int i=0;i<P;i++) {
        total += args[i].partial_sum;
        for (int j=0;j<hist_size;j++) hist[j] += args[i].local_hist[j];
    }

    double elapsed = (double)(t1-t0)/CLOCKS_PER_SEC;
    printf("Total sum: %ld\n", total);
    printf("Elapsed (parallel P=%d): %.6fs\n", P, elapsed);
    printf("Histogram (first %d bins):\n", hist_size<20?hist_size:20);
    for (int i=0;i< (hist_size<20?hist_size:20); i++) printf("%d: %d\n", i, hist[i]);

    // cleanup
    for (int i=0;i<P;i++) free(local_hists[i]);
    free(local_hists); free(hist); free(args); free(threads); free(arr);
    return 0;
}
