#include "./netbuf/netbuf.h"

#if defined(_WIN32) || defined(_WIN64)

    #include <winsock2.h>
    typedef SOCKET net_socket_t;

#else

    #include <sys/socket.h>
    #include <netinet/in.h>
    typedef int net_socket_t;

    static int set_nonblocking(int sock);

#endif

#define DEFAULT_PORT 8080

/* typedef struct Socket {
    union {
        int status;
        struct {
            net_socket_t fd;
            int port;
            struct sockaddr_in addr;
            socklen_t addrLen;
        } socket;
    };
} Socket; */

typedef struct Socket {
    net_socket_t fd;
} Socket;

void send_buf_to(Socket *sock, struct sockaddr_in *addr, NetBuf *buf);
int recv_buf_from(Socket *sock, struct sockaddr_in *addr, NetBuf *buf);

Socket create_server_udp_sock(const int port);
Socket create_client_udp_sock(void);
struct sockaddr_in get_server_address(const char *server_ip, const int port);

void close_socket(Socket *sock);
