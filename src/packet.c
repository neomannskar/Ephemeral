#include "../network/network.h"
#include "packet.h"

#include <stdio.h>

void serialize_player_packet(PlayerStatePacket *pack, NetBuf *buf) {
    for (int i = 0; i < PLAYER_NAME_LEN_MAX; ++i) {
        nb_write_u8(buf, pack->name[i]);
    } nb_write_u8(buf, '\0');

    nb_write_float(buf, pack->position.x);
    nb_write_float(buf, pack->position.y);
    nb_write_float(buf, pack->position.z);
}

void deserialize_player_packet(NetBuf *buf, PlayerStatePacket *pack) {
    for (int i = 0; i < PLAYER_NAME_LEN_MAX; ++i) {
        pack->name[i] = nb_read_u8(buf);
    } pack->name[PLAYER_NAME_LEN_MAX] = nb_read_u8(buf);
    
    pack->position.x = nb_read_float(buf);
    pack->position.y = nb_read_float(buf);
    pack->position.z = nb_read_float(buf);
}

void serialize_world_packet(WorldStatePacket *pack, NetBuf *buf) {
    if (pack->num_players > CLIENT_MAX) {
        printf("Number of players exceeded max of: %d\n", CLIENT_MAX);
        exit(1);
    }
    
    nb_write_u8(buf, pack->num_players); 
    
    for (int i = 0; i < pack->num_players; ++i) {
        int base = i * (PLAYER_NAME_LEN_MAX + 1);
        for (int j = 0; j < PLAYER_NAME_LEN_MAX; ++j) {
            nb_write_u8(buf, pack->names[base + j]);
        } nb_write_u8(buf, '\0');
    }

    for (int i = 0; i < pack->num_players; ++i) {
        nb_write_float(buf, pack->positions[i].x);
        nb_write_float(buf, pack->positions[i].y);
        nb_write_float(buf, pack->positions[i].z);
    }
}

void deserialize_world_packet(NetBuf *buf, WorldStatePacket *pack) {
    pack->num_players = nb_read_u8(buf);

    if (pack->num_players > CLIENT_MAX) {
        printf("Number of players exceeded max of: %d\n", CLIENT_MAX);
        exit(1);
    }

    for (int i = 0; i < pack->num_players; ++i) {
        int base = i * (PLAYER_NAME_LEN_MAX + 1);
        for (int j = 0; j < PLAYER_NAME_LEN_MAX; ++j) {
            pack->names[base + j] = nb_read_u8(buf);
        } pack->names[base + PLAYER_NAME_LEN_MAX] = nb_read_u8(buf);
    }

    for (int i = 0; i < pack->num_players; ++i) {
        pack->positions[i].x = nb_read_float(buf);
        pack->positions[i].y = nb_read_float(buf);
        pack->positions[i].z = nb_read_float(buf);
    }
}
