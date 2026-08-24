#include "network.h"

#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include <stdio.h>

static int set_nonblocking(int sock) {
    int flags = fcntl(sock, F_GETFL, 0);
    if (flags == -1) { return -1; }
    return fcntl(sock, F_SETFL, flags | O_NONBLOCK);
}

void send_buf_to(Socket *sock, struct sockaddr_in *addr, NetBuf *buf) {
    sendto(
        sock->fd,
        buf->data,
        buf->size,
        0,
        (struct sockaddr*)addr,
        sizeof(*addr)
    );
}

int recv_buf_from(Socket *sock, struct sockaddr_in *addr, NetBuf *buf) {
    socklen_t addrLen = sizeof(*addr);
    ssize_t rbytes = recvfrom(
        sock->fd,
        buf->data,
        NETBUF_BUFFER_SIZE,
        0,
        (struct sockaddr*)addr,
        &addrLen
    );

    if (rbytes > 0) {
        buf->size = (size_t)rbytes;
        return 1;
    }

    if (rbytes < 0) {
        if (errno != EWOULDBLOCK && errno != EAGAIN) {
            perror("recvfrom error");
        }
    }

    return 0;
}

Socket create_server_udp_sock(const int port) {
    int sockFd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockFd < 0) {
        perror("Socket Error");
        exit(1);
    }

    set_nonblocking(sockFd);

    struct sockaddr_in serverAddr = {
        .sin_family = AF_INET,
        .sin_port = htons(port),
        .sin_addr.s_addr = INADDR_ANY
    };

    if (bind(sockFd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("Bind Error");
        close(sockFd);
        exit(1);
    }

    printf("Server running on %d...\n", port);
    return (Socket){ .fd = sockFd };
}

Socket create_client_udp_sock(void) {
    int sockFd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sockFd < 0) {
        perror("Socket Error");
        exit(1);
    }

    set_nonblocking(sockFd);
    return (Socket){ .fd = sockFd };
}

struct sockaddr_in get_server_address(const char *server_ip, const int port) {
    struct sockaddr_in server_addr = { 0 };
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, server_ip, &server_addr.sin_addr);

    return server_addr;
}

void close_socket(Socket *sock) {
    close(sock->fd);
}
