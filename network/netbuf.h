#pragma once
#include <stdlib.h>

#if  defined(_WIN32)  || defined(_WIN64)
    #include <stdint.h>
#endif

#ifndef _NETBUF_H
#define _NETBUF_H
    #ifndef NETBUF_BUFFER_SIZE
        #define NETBUF_BUFFER_SIZE 512
    #endif
#endif

typedef struct {
    uint8_t data[NETBUF_BUFFER_SIZE];
    size_t size;
    size_t offset;
} NetBuf;

void nb_clear(NetBuf *buf);

int nb_write_u8(NetBuf *buf, const uint8_t value);
int nb_write_u16(NetBuf *buf, const uint16_t value);
int nb_write_float(NetBuf *buf, const float value);

uint8_t nb_read_u8(NetBuf *buf);
uint16_t nb_read_u16(NetBuf *buf);
float nb_read_float(NetBuf *buf);
