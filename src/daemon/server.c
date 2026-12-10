#include "server.h"

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <syslog.h>
#include <unistd.h>

#define POLL_TIMEOUT_MS 1000
#define BACKLOG 16

int server_listen(const char *path)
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
    unlink(path); /* socket de una ejecución anterior */
    if (bind(fd, (struct sockaddr *)&address, sizeof address) != 0 ||
        chmod(path, 0666) != 0 || listen(fd, BACKLOG) != 0) {
        int saved = errno;
        close(fd);
        errno = saved;
        return -1;
    }
    return fd;
}

/* Lee un mensaje, identifica al usuario por el kernel y responde. */
static void serve_client(int fd, const AlertHandler *handler)
{
    struct timeval timeout = {.tv_sec = 1};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);

    struct ucred peer;
    socklen_t peer_size = sizeof peer;
    if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &peer, &peer_size) != 0) {
        return;
    }
    /* Un byte de más permite detectar mensajes demasiado largos. */
    unsigned char buffer[sizeof(AlertRequest) + 1];
    ssize_t length = recv(fd, buffer, sizeof buffer, 0);
    int32_t status = alert_handler_handle(handler, buffer,
                                          length < 0 ? 0 : (size_t)length,
                                          peer.uid);
    send(fd, &status, sizeof status, MSG_NOSIGNAL);
}

void server_run(int listen_fd, const AlertHandler *handler,
                volatile sig_atomic_t *stop)
{
    struct pollfd watch = {.fd = listen_fd, .events = POLLIN};
    while (!*stop) {
        int ready = poll(&watch, 1, POLL_TIMEOUT_MS);
        if (ready < 0 && errno != EINTR) {
            syslog(LOG_ERR, "poll: %s", strerror(errno));
            return;
        }
        if (ready <= 0) {
            continue; /* señal o tiempo agotado: revisa *stop */
        }
        int client = accept4(listen_fd, NULL, NULL, SOCK_CLOEXEC);
        if (client >= 0) {
            serve_client(client, handler);
            close(client);
        }
    }
}
