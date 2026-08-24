#include "network.h"
#include <stdio.h>
#include <stdlib.h>

#if defined(_WIN32) || defined(_WIN64)
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "Ws2_32.lib")
    #define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)

    void net_init(void) {
        WSADATA wsaData;
        int startupResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (startupResult != 0) {
            printf("WSAStartup failed with error: %d\n", startupResult);
            exit(1);
        }
    }
    
    void net_cleanup(void) {
        WSACleanup();
    }

    static int set_nonblocking(SOCKET sock) {
        u_long mode = 1;
        return ioctlsocket(sock, FIONBIO, &mode);
    }

    void send_buf_to(Socket *sock, NetAddress *addr, NetBuf *buf) {
        sendto((SOCKET)sock->fd, (const char *)buf->data, (int)buf->size, 0,
               (struct sockaddr*)addr->data, sizeof(struct sockaddr_in));
    }

    int recv_buf_from(Socket *sock, NetAddress *addr, NetBuf *buf) {
        int addrLen = sizeof(struct sockaddr_in);
        int rbytes = recvfrom((SOCKET)sock->fd, (char *)buf->data, NETBUF_BUFFER_SIZE, 0,
                              (struct sockaddr*)addr->data, &addrLen);

        if (rbytes > 0) {
            buf->size = (size_t)rbytes;
            return 1;
        }

        if (rbytes == SOCKET_ERROR) {
            int err = WSAGetLastError();
            if (err != WSAEWOULDBLOCK) {
                fprintf(stderr, "recvfrom error: %d\n", err);
            }
        }
        return 0;
    }

    Socket create_server_udp_sock(const int port) {
        SOCKET sockFd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (sockFd == INVALID_SOCKET) {
            fprintf(stderr, "Socket Error: %d\n", WSAGetLastError());
            exit(1);
        }

        set_nonblocking(sockFd);
        
        BOOL bNewBehavior = FALSE;
        DWORD dwBytesReturned = 0;
        WSAIoctl(sockFd, SIO_UDP_CONNRESET, &bNewBehavior, sizeof bNewBehavior, NULL, 0, &dwBytesReturned, NULL, NULL);

        struct sockaddr_in serverAddr = { 0 };
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(port);
        serverAddr.sin_addr.s_addr = INADDR_ANY;

        if (bind(sockFd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
            fprintf(stderr, "Bind Error: %d\n", WSAGetLastError());
            closesocket(sockFd);
            exit(1);
        }
        printf("Server running on %d...\n", port);
        return (Socket){ .fd = (uintptr_t)sockFd };
    }

    Socket create_client_udp_sock(void) {
        SOCKET sockFd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (sockFd == INVALID_SOCKET) {
            fprintf(stderr, "Socket Error: %d\n", WSAGetLastError());
            exit(1);
        }
        set_nonblocking(sockFd);
        return (Socket){ .fd = (uintptr_t)sockFd };
    }

    NetAddress get_server_address(const char *server_ip, const int port) {
        NetAddress net_addr = { 0 };
        struct sockaddr_in *server_addr = (struct sockaddr_in *)net_addr.data;
        
        server_addr->sin_family = AF_INET;
        server_addr->sin_port = htons(port);
        inet_pton(AF_INET, server_ip, &server_addr->sin_addr);
        
        return net_addr;
    }

    void close_socket(Socket *sock) {
        closesocket((SOCKET)sock->fd);
    }

#else
    #include <fcntl.h>
    #include <unistd.h>
    #include <errno.h>
    #include <arpa/inet.h>
    #include <sys/socket.h>

    void net_init(void) {}

    void net_cleanup(void); {}

    static int set_nonblocking(int sock) {
        int flags = fcntl(sock, F_GETFL, 0);
        if (flags == -1) { return -1; }
        return fcntl(sock, F_SETFL, flags | O_NONBLOCK);
    }

    void send_buf_to(Socket *sock, NetAddress *addr, NetBuf *buf) {
        sendto((int)sock->fd, buf->data, buf->size, 0,
               (struct sockaddr*)addr->data, sizeof(struct sockaddr_in));
    }

    int recv_buf_from(Socket *sock, NetAddress *addr, NetBuf *buf) {
        socklen_t addrLen = sizeof(struct sockaddr_in);
        ssize_t rbytes = recvfrom((int)sock->fd, buf->data, NETBUF_BUFFER_SIZE, 0,
                                  (struct sockaddr*)addr->data, &addrLen);

        if (rbytes > 0) {
            buf->size = (size_t)rbytes;
            return 1;
        }

        if (rbytes < 0 && errno != EWOULDBLOCK && errno != EAGAIN) {
            perror("recvfrom error");
        }
        return 0;
    }

    Socket create_server_udp_sock(const int port) {
        int sockFd = socket(AF_INET, SOCK_DGRAM, 0);
        if (sockFd < 0) { perror("Socket Error"); exit(1); }
        
        set_nonblocking(sockFd);

        struct sockaddr_in serverAddr = {
            .sin_family = AF_INET,
            .sin_port = htons(port),
            .sin_addr.s_addr = INADDR_ANY
        };

        if (bind(sockFd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0) {
            perror("Bind Error"); close(sockFd); exit(1);
        }

        printf("Server running on %d...\n", port);
        return (Socket){ .fd = (uintptr_t)sockFd };
    }

    Socket create_client_udp_sock(void) {
        int sockFd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (sockFd < 0) { perror("Socket Error"); exit(1); }
        set_nonblocking(sockFd);
        return (Socket){ .fd = (uintptr_t)sockFd };
    }

    NetAddress get_server_address(const char *server_ip, const int port) {
        NetAddress net_addr = { 0 };
        struct sockaddr_in *server_addr = (struct sockaddr_in *)net_addr.data;
        
        server_addr->sin_family = AF_INET;
        server_addr->sin_port = htons(port);
        inet_pton(AF_INET, server_ip, &server_addr->sin_addr);

        return net_addr;
    }

    void close_socket(Socket *sock) {
        close((int)sock->fd);
    }
#endif
