#include "common.h"
#include <sys/time.h>

#define LIMIT 32
#define NAME 32

struct client {
    char login[NAME];
    char line[SIZE];
    int length;
};

static struct pollfd sockets[LIMIT + 1];
static struct client clients[LIMIT + 1];
static const char file_name[] = "history.txt";

static void disconnect(int id)
{
    close(sockets[id].fd);
    sockets[id].fd = -1;
    clients[id].login[0] = '\0';
    clients[id].length = 0;
}

static int reply(int id, const char *line)
{
    if (send_line(sockets[id].fd, line) < 0) {
        disconnect(id);
        return -1;
    }
    return 0;
}

static int valid_login(const char *login)
{
    const char allowed[] = "abcdefghijklmnopqrstuvwxyz"
                           "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_";
    size_t length = strlen(login);
    return length > 0 && length < NAME && strspn(login, allowed) == length;
}

static int find_client(const char *login)
{
    for (int i = 1; i <= LIMIT; i++) {
        if (strcmp(clients[i].login, login) == 0) {
            return i;
        }
    }
    return -1;
}

static void send_msg(int id, const char *peer, const char *text)
{
    int receiver = find_client(peer);
    const char *sender = clients[id].login;
    char line[SIZE + NAME + 8];

    if (receiver == -1) {
        reply(id, "Пользователь не подключён.\n");
        return;
    }
    char byte;
    int fd = sockets[receiver].fd;
    ssize_t pending = recv(fd, &byte, 1, MSG_PEEK | MSG_DONTWAIT);
    if (pending == 0 || (pending < 0 && errno != EAGAIN && errno != EINTR)) {
        disconnect(receiver);
        reply(id, "Пользователь не подключён.\n");
        return;
    }
    FILE *file = fopen(file_name, "a");
    if (!file) {
        reply(id, "Не удалось открыть историю. Отправка отменена.\n");
        return;
    }
    snprintf(line, sizeof(line), "%s: %s\n", sender, text);
    if (reply(receiver, line) < 0) {
        fclose(file);
        reply(id, "Ошибка доставки.\n");
        return;
    }
    int written = fprintf(file, "%s %s %s\n", sender, peer, text);
    if (fclose(file) != 0 || written < 0) {
        reply(id, "Отправлено, но история не сохранена.\n");
    } else {
        reply(id, "Отправлено.\n");
    }
}

static void show_history(int id, const char *peer, const char *query)
{
    FILE *file = fopen(file_name, "r");
    if (!file) {
        if (errno == ENOENT) {
            reply(id, "Ничего не найдено.\n");
        } else {
            reply(id, "Ошибка открытия истории.\n");
        }
        return;
    }

    char line[SIZE + 2 * NAME + 16];
    char result[sizeof(line) + 8];
    const char *login = clients[id].login;
    int count = 0;
    while (fgets(line, sizeof(line), file)) {
        char *receiver = strchr(line, ' ');
        if (!receiver) {
            continue;
        }
        *receiver = '\0';
        receiver++;
        char *text = strchr(receiver, ' ');
        if (!text) {
            continue;
        }
        *text = '\0';
        text++;
        int outgoing = strcmp(line, login) == 0 && strcmp(receiver, peer) == 0;
        int incoming = strcmp(line, peer) == 0 && strcmp(receiver, login) == 0;
        if ((outgoing || incoming) && strstr(text, query)) {
            snprintf(result, sizeof(result), "%s -> %s: %s", line, receiver, text);
            if (reply(id, result) < 0) {
                fclose(file);
                return;
            }
            count++;
        }
    }
    if (ferror(file)) {
        reply(id, "Ошибка чтения истории.\n");
    } else if (count == 0) {
        reply(id, "Ничего не найдено.\n");
    } else {
        reply(id, "Конец выборки.\n");
    }
    fclose(file);
}

static void handle_line(int id, char *line)
{
    if (!clients[id].login[0]) {
        if (!valid_login(line)) {
            reply(id, "Логин должен содержать 1–31 символ из A-Z, a-z, 0-9, _.\n");
        } else if (find_client(line) != -1) {
            reply(id, "Логин занят.\n");
        } else {
            strcpy(clients[id].login, line);
            reply(id, "Вход выполнен.\n");
            return;
        }
        if (sockets[id].fd >= 0) {
            disconnect(id);
        }
        return;
    }

    if (strcmp(line, "/quit") == 0) {
        disconnect(id);
        return;
    }
    char *peer = strchr(line, ' ');
    if (!peer) {
        reply(id, "Неверная команда.\n");
        return;
    }
    *peer = '\0';
    peer++;
    char *text = strchr(peer, ' ');
    if (text) {
        *text = '\0';
        text++;
    }
    if (!valid_login(peer) || strcmp(peer, clients[id].login) == 0) {
        reply(id, "Неверный логин собеседника.\n");
    } else if (!text && strcmp(line, "/history") == 0) {
        show_history(id, peer, "");
    } else if (!text || !text[strspn(text, " \t")]) {
        reply(id, "Неверная команда или отсутствует текст.\n");
    } else if (strcmp(line, "/msg") == 0) {
        send_msg(id, peer, text);
    } else if (strcmp(line, "/search") == 0) {
        show_history(id, peer, text);
    } else {
        reply(id, "Неверная команда.\n");
    }
}

static void read_client(int id)
{
    char buffer[SIZE];
    struct client *client = &clients[id];
    ssize_t count = recv(sockets[id].fd, buffer, sizeof(buffer), 0);
    if (count < 0 && errno == EINTR) {
        return;
    }
    if (count <= 0) {
        disconnect(id);
        return;
    }
    for (int i = 0; i < count; i++) {
        if (buffer[i] == '\n') {
            client->line[client->length] = '\0';
            client->length = 0;
            handle_line(id, client->line);
            if (sockets[id].fd < 0) {
                return;
            }
        } else if (!buffer[i] || buffer[i] == '\r' || client->length == SIZE - 1) {
            send_line(sockets[id].fd, "Недопустимая или слишком длинная строка.\n");
            disconnect(id);
            return;
        } else {
            client->line[client->length++] = buffer[i];
        }
    }
}

static void add_client(void)
{
    int fd = accept(sockets[0].fd, NULL, NULL);
    if (fd < 0) {
        perror("Ошибка принятия подключения");
        return;
    }
    struct timeval timeout = {.tv_sec = 2};
    if (setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("Ошибка настройки тайм-аута");
        close(fd);
        return;
    }
    for (int i = 1; i <= LIMIT; i++) {
        if (sockets[i].fd == -1) {
            sockets[i].fd = fd;
            return;
        }
    }
    send_line(fd, "Сервер заполнен.\n");
    close(fd);
}

int main(void)
{
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("Ошибка создания сокета");
        return 1;
    }
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };
    int reuse = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0 ||
        bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0 ||
        listen(server_fd, LIMIT) < 0) {
        perror("Ошибка запуска сервера");
        close(server_fd);
        return 1;
    }
    for (int i = 0; i <= LIMIT; i++) {
        sockets[i].events = POLLIN;
        sockets[i].fd = -1;
    }
    sockets[0].fd = server_fd;
    printf("Сервер запущен на 127.0.0.1:%d\n", PORT);
    while (1) {
        if (poll(sockets, LIMIT + 1, -1) < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("Ошибка ожидания");
            return 1;
        }
        for (int i = 1; i <= LIMIT; i++) {
            if (sockets[i].fd >= 0 && sockets[i].revents) {
                read_client(i);
            }
        }
        if (sockets[0].revents & POLLIN) {
            add_client();
        }
    }
}
