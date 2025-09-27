#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define NUM_CAVALOS 5
#define DISTANCIA 50

pthread_mutex_t mutex;
int posicoes[NUM_CAVALOS] = {0};
int vencedor = -1;

void *cavalo(void *arg) {
    int id = *(int *)arg;

    while (posicoes[id] < DISTANCIA) {
        usleep((rand() % 200 + 100) * 1000); // atraso aleatório (100–300ms)
        int passo = rand() % 5 + 1;

        pthread_mutex_lock(&mutex);
        posicoes[id] += passo;
        if (posicoes[id] >= DISTANCIA && vencedor == -1) {
            vencedor = id;
        }
        pthread_mutex_unlock(&mutex);
    }

    pthread_exit(NULL);
}

int main() {
    srand(time(NULL));
    pthread_t threads[NUM_CAVALOS];
    int ids[NUM_CAVALOS];
    int aposta;

    printf("==== Corrida de Cavalos ====\n");
    printf("Escolha seu cavalo (0 a %d): ", NUM_CAVALOS - 1);
    scanf("%d", &aposta);

    pthread_mutex_init(&mutex, NULL);

    for (int i = 0; i < NUM_CAVALOS; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, cavalo, &ids[i]);
    }

    // acompanhar corrida
    int terminou = 0;
    while (!terminou) {
        sleep(1);
        pthread_mutex_lock(&mutex);
        system("clear"); // no Windows, use "cls"
        printf("Corrida em andamento...\n");
        terminou = (vencedor != -1);
        for (int i = 0; i < NUM_CAVALOS; i++) {
            printf("Cavalo %d: ", i);
            for (int j = 0; j < posicoes[i] && j < DISTANCIA; j++) {
                printf("-");
            }
            if (posicoes[i] >= DISTANCIA) printf("🏁");
            printf("\n");
        }
        pthread_mutex_unlock(&mutex);
    }

    for (int i = 0; i < NUM_CAVALOS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("\nCorrida finalizada! Vencedor: Cavalo %d\n", vencedor);
    if (vencedor == aposta) {
        printf("🎉 Parabéns! Você ganhou a aposta!\n");
    } else {
        printf("😢 Você perdeu a aposta.\n");
    }

    pthread_mutex_destroy(&mutex);
    return 0;
}
