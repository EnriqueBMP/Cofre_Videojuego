#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PUERTO 5000

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Uso: %s TOMAR|DEPOSITAR|CONSULTAR <cantidad> oro|plata|gemas\n", argv[0]);
        fprintf(stderr, "Ej:  %s TOMAR 10 oro\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    char mensaje[128], buffer[256];
    snprintf(mensaje, sizeof(mensaje), "%s %s %s", argv[1], argv[2], argv[3]);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) { perror("socket"); exit(EXIT_FAILURE); }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(PUERTO);
    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) <= 0) {
        perror("inet_pton"); close(sockfd); exit(EXIT_FAILURE);
    }

    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect"); close(sockfd); exit(EXIT_FAILURE);
    }

    if (send(sockfd, mensaje, strlen(mensaje), 0) < 0) {
        perror("send"); close(sockfd); exit(EXIT_FAILURE);
    }

    int bytes = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
    if (bytes < 0) { perror("recv"); close(sockfd); exit(EXIT_FAILURE); }
    buffer[bytes] = '\0';

    printf("%s\n", buffer);
    close(sockfd);
    return 0;
}
