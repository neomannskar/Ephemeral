#ifndef NETWORK_H
#define NETWORK_H

#include <stdint.h>
#include <stddef.h>

// Assume NetBuf is defined here or included
#include "netbuf.h" 

// A platform-independent socket representation.
// uintptr_t safely holds a 64-bit SOCKET on Windows or a 32-bit int on Linux.
typedef struct {
    uintptr_t fd;
} Socket;

// A platform-independent representation of sockaddr_in.
// sockaddr_in is exactly 16 bytes on both Windows and POSIX.
typedef struct {
    uint8_t data[16];
} NetAddress;

void net_init(void);
void net_cleanup(void);

Socket create_server_udp_sock(const int port);
Socket create_client_udp_sock(void);
NetAddress get_server_address(const char *server_ip, const int port);

void send_buf_to(Socket *sock, NetAddress *addr, NetBuf *buf);
int recv_buf_from(Socket *sock, NetAddress *addr, NetBuf *buf);
void close_socket(Socket *sock);

#endif // NETWORK_H
