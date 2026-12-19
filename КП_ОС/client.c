#include "common.h"

int main(void)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("Ошибка создания сокета");
        return 1;
    }
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("Ошибка подключения");
        close(fd);
        return 1;
    }

    struct pollfd inputs[2] = {
        {.fd = fd, .events = POLLIN},
        {.fd = STDIN_FILENO, .events = POLLIN}
    };
    setbuf(stdin, NULL);
    setbuf(stdout, NULL);
    puts("/msg логин текст | /history логин | /search логин текст | /quit");
    printf("Введите логин: ");
    char buffer[SIZE + 1];
    int status = 0;
    while (1) {
        if (poll(inputs, 2, -1) < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("Ошибка ожидания");
            status = 1;
            break;
        }
        if (inputs[0].revents) {
            ssize_t count = recv(fd, buffer, sizeof(buffer), 0);
            if (count < 0 && errno == EINTR) {
                continue;
            }
            if (count <= 0) {
                if (count < 0) {
                    perror("Ошибка получения");
                    status = 1;
                } else {
                    puts("Соединение закрыто.");
                }
                break;
            }
            fwrite(buffer, 1, count, stdout);
        }
        if (inputs[1].revents) {
            if (!fgets(buffer, sizeof(buffer), stdin)) {
                shutdown(fd, SHUT_WR);
                inputs[1].fd = -1;
                continue;
            }
            if (!strchr(buffer, '\n')) {
                int symbol;
                do {
                    symbol = getchar();
                } while (symbol != '\n' && symbol != EOF);
                puts("Строка слишком длинная или не завершена.");
                continue;
            }
            if (send_line(fd, buffer) < 0) {
                perror("Ошибка отправки");
                status = 1;
                break;
            }
            if (strcmp(buffer, "/quit\n") == 0) {
                inputs[1].fd = -1;
            }
        }
    }
    close(fd);
    return status;
}
