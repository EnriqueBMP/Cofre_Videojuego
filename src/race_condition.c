#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define NUM_HILOS    8
#define OPS_POR_HILO 1000
#define INICIAL      10000
#define LOG_FILE     "../results/logs/race_condition.log"

static int cofre_sin_mutex = INICIAL;
static int cofre_con_mutex = INICIAL;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static FILE *log_fp = NULL;

void *tomar_sin_mutex(void *arg) {
    (void)arg;
    for (int i = 0; i < OPS_POR_HILO; i++) {
        if (cofre_sin_mutex >= 1) {
            int tmp = cofre_sin_mutex;
            tmp -= 1;
            cofre_sin_mutex = tmp;
        }
    }
    return NULL;
}

void *tomar_con_mutex(void *arg) {
    (void)arg;
    for (int i = 0; i < OPS_POR_HILO; i++) {
        pthread_mutex_lock(&mutex);
        if (cofre_con_mutex >= 1)
            cofre_con_mutex -= 1;
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

void correr_experimento(const char *nombre, void *(*fn)(void *), int *resultado) {
    pthread_t hilos[NUM_HILOS];
    for (int i = 0; i < NUM_HILOS; i++)
        pthread_create(&hilos[i], NULL, fn, NULL);
    for (int i = 0; i < NUM_HILOS; i++)
        pthread_join(hilos[i], NULL);

    int total_ops = NUM_HILOS * OPS_POR_HILO;
    int esperado  = (INICIAL - total_ops < 0) ? 0 : INICIAL - total_ops;
    int real      = (fn == tomar_sin_mutex) ? cofre_sin_mutex : cofre_con_mutex;
    int perdidos  = real - esperado;

    printf("=== %s ===\n", nombre);
    printf("  Hilos:           %d\n", NUM_HILOS);
    printf("  Ops por hilo:    %d\n", OPS_POR_HILO);
    printf("  Total ops:       %d\n", total_ops);
    printf("  Valor esperado:  %d\n", esperado);
    printf("  Valor real:      %d\n", real);
    printf("  Diferencia:      %d  %s\n\n",
        perdidos, (perdidos != 0) ? "<-- race condition detectada" : "<-- correcto");

    if (log_fp) {
        fprintf(log_fp, "=== %s ===\n", nombre);
        fprintf(log_fp, "hilos=%d ops_por_hilo=%d total_ops=%d\n", NUM_HILOS, OPS_POR_HILO, total_ops);
        fprintf(log_fp, "esperado=%d real=%d diferencia=%d\n\n", esperado, real, perdidos);
    }

    *resultado = real;
}

int main(void) {
    log_fp = fopen(LOG_FILE, "w");
    if (!log_fp) log_fp = stdout;

    fprintf(log_fp, "EXPERIMENTO: Condicion de Carrera\n");
    fprintf(log_fp, "valor_inicial=%d\n\n", INICIAL);
    printf("=== EXPERIMENTO: Condicion de Carrera ===\n");
    printf("Valor inicial del cofre: %d\n\n", INICIAL);

    int r1, r2;
    correr_experimento("SIN MUTEX  (race condition)", tomar_sin_mutex, &r1);
    correr_experimento("CON MUTEX  (sincronizado)",   tomar_con_mutex,  &r2);

    printf("--- RESUMEN ---\n");
    printf("  Sin mutex -> %d  (inconsistente por race condition)\n", r1);
    printf("  Con mutex -> %d  (resultado correcto)\n", r2);

    if (log_fp) {
        fprintf(log_fp, "--- RESUMEN ---\n");
        fprintf(log_fp, "sin_mutex=%d con_mutex=%d\n", r1, r2);
        if (log_fp != stdout) fclose(log_fp);
    }

    pthread_mutex_destroy(&mutex);
    return 0;
}
