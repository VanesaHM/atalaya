#include "alert_client.h"

#include <errno.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include "alert.h"

#define REPLY_TIMEOUT_SECONDS 5 /* el demonio mide durante ~0,5 s */

static int connect_to(const char *path)
{
    struct sockaddr_un address = {.sun_family = AF_UNIX};
    if (strlen(path) >= sizeof address.sun_path) {
        errno = ENAMETOOLONG;
        return -1;
    }
    strcpy(address.sun_path, path);

    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        return -1;
    }
    struct timeval timeout = {.tv_sec = REPLY_TIMEOUT_SECONDS};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
    if (connect(fd, (struct sockaddr *)&address, sizeof address) != 0) {
        int saved = errno;
        close(fd);
        errno = saved;
        return -1;
    }
    return fd;
}

int alert_client_send(const char *socket_path, pid_t pid,
                      unsigned long long start_time, int32_t *status)
{
    int fd = connect_to(socket_path);
    if (fd < 0) {
        return -1;
    }
    AlertRequest request = {.version = ALERT_PROTOCOL_VERSION,
                            .pid = (int32_t)pid,
                            .start_time = start_time};
    int result = -1;
    if (send(fd, &request, sizeof request, MSG_NOSIGNAL) == (ssize_t)sizeof request) {
        ssize_t length = recv(fd, status, sizeof *status, MSG_WAITALL);
        if (length == (ssize_t)sizeof *status) {
            result = 0;
        } else if (length >= 0) {
            errno = EPROTO; /* respuesta incompleta */
        }
    }
    int saved = errno;
    close(fd);
    errno = saved;
    return result;
}
