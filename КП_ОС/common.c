#include "common.h"

int send_line(int fd, const char *line)
{
    size_t left = strlen(line);
    while (left > 0) {
        ssize_t sent = send(fd, line, left, MSG_NOSIGNAL);
        if (sent < 0 && errno == EINTR) {
            continue;
        }
        if (sent <= 0) {
            return -1;
        }
        line += sent;
        left -= sent;
    }
    return 0;
}
