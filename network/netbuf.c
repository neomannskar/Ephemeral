#include "netbuf.h"
#include <string.h>

#include <winsock2.h> // for hton and nton variants

void nb_clear(NetBuf *buf) {
    memset(buf->data, 0, NETBUF_BUFFER_SIZE);
    buf->size = 0;
    buf->offset = 0;
}

int nb_write_u8(NetBuf *buf, const uint8_t value) {
    if (buf->size + sizeof(value) <= NETBUF_BUFFER_SIZE) {
        buf->data[buf->size] = value;
        buf->size += sizeof(value);
        return EXIT_SUCCESS;
    }

    return EXIT_FAILURE;
}

int nb_write_u16(NetBuf *buf, const uint16_t value) {
    if (buf->size + sizeof(value) <= NETBUF_BUFFER_SIZE) {
        uint16_t net_val = htons(value);
        memcpy(buf->data + buf->size, &net_val, sizeof(net_val));
        buf->size += sizeof(net_val);
        return EXIT_SUCCESS;
    }

    return EXIT_FAILURE;
}

int nb_write_float(NetBuf *buf, const float value) {
    if (buf->size + sizeof(value) <= NETBUF_BUFFER_SIZE) {
        uint32_t bits;
        memcpy(&bits, &value, sizeof(bits));
        bits = htonl(bits);
        
        memcpy(buf->data + buf->size, &bits, sizeof(bits));
        buf->size += sizeof(bits);
        return EXIT_SUCCESS;
    }

    return EXIT_FAILURE;
}

uint8_t nb_read_u8(NetBuf *buf) {
    uint8_t value = 0;
    if (buf->offset + sizeof(value) <= buf->size) {
        value = buf->data[buf->offset];
        buf->offset += sizeof(value);
    }
    return value;
}

uint16_t nb_read_u16(NetBuf *buf) {
    uint16_t value = 0;
    if (buf->offset + sizeof(value) <= buf->size) {
        memcpy(&value, buf->data + buf->offset, sizeof(value));
        buf->offset += sizeof(value);
        value = ntohs(value);
    }
    return value;
}

float nb_read_float(NetBuf *buf) {
    float value = 0.0f;
    if (buf->offset + sizeof(uint32_t) <= buf->size) {
        uint32_t bits;
        memcpy(&bits, buf->data + buf->offset, sizeof(bits));
        buf->offset += sizeof(bits);
        bits = ntohl(bits);
        memcpy(&value, &bits, sizeof(value));
    }
    return value;
}
