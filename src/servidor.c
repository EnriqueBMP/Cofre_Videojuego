#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PUERTO       5000
#define MAX_CLIENTES 8
#define LOG_FILE     "../results/logs/servidor.log"

typedef struct {
    int oro;
    int plata;
    int gemas;
} Cofre;

static Cofre cofre = {100, 200, 50};
static pthread_mutex_t mutex_cofre = PTHREAD_MUTEX_INITIALIZER;
static int operaciones_totales = 0;
static FILE *log_fp = NULL;
static pthread_mutex_t mutex_log = PTHREAD_MUTEX_INITIALIZER;

void log_evento(const char *msg) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    char ts[20];
    strftime(ts, sizeof(ts), "%H:%M:%S", tm_info);
    pthread_mutex_lock(&mutex_log);
    if (log_fp) { fprintf(log_fp, "[%s] %s\n", ts, msg); fflush(log_fp); }
    printf("[%s] %s\n", ts, msg);
    pthread_mutex_unlock(&mutex_log);
}

typedef struct { int fd; int id; } ClienteArgs;

void *atender_cliente(void *arg) {
    ClienteArgs *ca = (ClienteArgs *)arg;
    int fd = ca->fd, id = ca->id;
    free(ca);

    char buf[256], respuesta[256], log_buf[768];

    snprintf(log_buf, sizeof(log_buf), "Cliente #%d conectado (fd=%d)", id, fd);
    log_evento(log_buf);

    int bytes = recv(fd, buf, sizeof(buf) - 1, 0);
    if (bytes <= 0) { close(fd); return NULL; }
    buf[bytes] = '\0';

    char tipo[16], recurso[16];
    int cantidad;
    int parsed = sscanf(buf, "%15s %d %15s", tipo, &cantidad, recurso);

    if (parsed == 3) {
        pthread_mutex_lock(&mutex_cofre);

        int *ptr = NULL;
        if      (strcmp(recurso, "oro")   == 0) ptr = &cofre.oro;
        else if (strcmp(recurso, "plata") == 0) ptr = &cofre.plata;
        else if (strcmp(recurso, "gemas") == 0) ptr = &cofre.gemas;

        if (!ptr) {
            snprintf(respuesta, sizeof(respuesta), "ERROR recurso desconocido: %s", recurso);
        } else if (strcmp(tipo, "TOMAR") == 0) {
            if (*ptr >= cantidad) {
                *ptr -= cantidad;
                operaciones_totales++;
                snprintf(respuesta, sizeof(respuesta),
                    "OK TOMAR %d %s | cofre={oro=%d,plata=%d,gemas=%d}",
                    cantidad, recurso, cofre.oro, cofre.plata, cofre.gemas);
            } else {
                snprintf(respuesta, sizeof(respuesta),
                    "FALLO sin recursos de %s (disponible=%d)", recurso, *ptr);
            }
        } else if (strcmp(tipo, "DEPOSITAR") == 0) {
            *ptr += cantidad;
            operaciones_totales++;
            snprintf(respuesta, sizeof(respuesta),
                "OK DEPOSITAR %d %s | cofre={oro=%d,plata=%d,gemas=%d}",
                cantidad, recurso, cofre.oro, cofre.plata, cofre.gemas);
        } else if (strcmp(tipo, "CONSULTAR") == 0) {
            snprintf(respuesta, sizeof(respuesta),
                "ESTADO cofre={oro=%d,plata=%d,gemas=%d} ops_totales=%d",
                cofre.oro, cofre.plata, cofre.gemas, operaciones_totales);
        } else {
            snprintf(respuesta, sizeof(respuesta), "ERROR comando desconocido: %s", tipo);
        }

        pthread_mutex_unlock(&mutex_cofre);
    } else {
        snprintf(respuesta, sizeof(respuesta),
            "ERROR formato invalido. Uso: TOMAR|DEPOSITAR|CONSULTAR <n> oro|plata|gemas");
    }

    snprintf(log_buf, sizeof(log_buf),
        "Cliente #%d | cmd='%s' | resp='%s'", id, buf, respuesta);
    log_evento(log_buf);

    send(fd, respuesta, strlen(respuesta), 0);
    close(fd);
    return NULL;
}

int main(void) {
    log_fp = fopen(LOG_FILE, "w");
    if (!log_fp) log_fp = stdout;

    int server_fd, opt = 1;
    struct sockaddr_in servidor;
    socklen_t tam = sizeof(servidor);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); exit(1); }
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&servidor, 0, sizeof(servidor));
    servidor.sin_family      = AF_INET;
    servidor.sin_port        = htons(PUERTO);
    servidor.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(server_fd, (struct sockaddr *)&servidor, sizeof(servidor)) < 0) {
        perror("bind"); close(server_fd); exit(1);
    }
    if (listen(server_fd, MAX_CLIENTES) < 0) {
        perror("listen"); close(server_fd); exit(1);
    }

    log_evento("Servidor iniciado en 127.0.0.1:5000");
    log_evento("Cofre inicial: {oro=100, plata=200, gemas=50}");
    printf("Presiona Ctrl+C para detener.\n");

    int cliente_id = 0;
    while (1) {
        int client_fd = accept(server_fd, (struct sockaddr *)&servidor, &tam);
        if (client_fd < 0) { perror("accept"); continue; }

        ClienteArgs *ca = malloc(sizeof(ClienteArgs));
        ca->fd = client_fd;
        ca->id = ++cliente_id;

        pthread_t hilo;
        pthread_create(&hilo, NULL, atender_cliente, ca);
        pthread_detach(hilo);
    }

    if (log_fp != stdout) fclose(log_fp);
    pthread_mutex_destroy(&mutex_cofre);
    pthread_mutex_destroy(&mutex_log);
    close(server_fd);
    return 0;
}
