#ifndef COMMON_H
#define COMMON_H

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 52626
#define SIZE 1024

int send_line(int fd, const char *line);

#endif
