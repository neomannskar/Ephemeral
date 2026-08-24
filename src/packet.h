#pragma once

#include "../network/netbuf/netbuf.h"

#include <stdlib.h>
#include <raylib.h>

#define CLIENT_MAX 16
#define PLAYER_NAME_LEN_MAX 31

typedef struct {
    uint8_t name[PLAYER_NAME_LEN_MAX + 1];
    Vector3 position;
} PlayerStatePacket;

typedef struct {
    uint8_t num_players;
    uint8_t names[CLIENT_MAX * (PLAYER_NAME_LEN_MAX + 1)];
    Vector3 positions[CLIENT_MAX];
} WorldStatePacket;

void serialize_player_packet(PlayerStatePacket *pack, NetBuf *buf);
void deserialize_player_packet(NetBuf *buf, PlayerStatePacket *pack);
void serialize_world_packet(WorldStatePacket *pack, NetBuf *buf);
void deserialize_world_packet(NetBuf *buf, WorldStatePacket *pack);
