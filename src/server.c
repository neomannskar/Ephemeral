#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "server.h"

#include <raylib.h>

typedef struct {
    int is_active;
    struct sockaddr_in address;
    PlayerStatePacket state;
    float last_seen_time;
} Client;

Client clients[CLIENT_MAX] = { 0 };

void server(const int port, Camera *camera) {
    SetWindowTitle("Descention (Server)");
    
    Socket sock = create_server_udp_sock(port);
    
    NetBuf p_buf, w_buf;

    PlayerStatePacket self = {
        .name = "HOST",
        .position = { 0.0f, 1.0f, 0.0f }
    };

    WorldStatePacket world = { 0 };

    Mesh cube = GenMeshCube(1.0f, 1.0f, 1.0f); // Generate a cube mesh
    Model cubeModel = LoadModelFromMesh(cube); // Load model from mesh

    Color colors[8] = { VIOLET, GREEN, BLUE, YELLOW, MAGENTA, RED, MAROON, GRAY };

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        // LOCAL UPDATE
        
        if (IsKeyDown(KEY_RIGHT)) self.position.x += 0.1f;
        if (IsKeyDown(KEY_LEFT)) self.position.x -= 0.1f;
        if (IsKeyDown(KEY_UP)) self.position.z -= 0.1f;
        if (IsKeyDown(KEY_DOWN)) self.position.z += 0.1f;
        
        // NETWORKING

        nb_clear(&p_buf);
        struct sockaddr_in sender_addr;

        while (recv_buf_from(&sock, &sender_addr, &p_buf)) {
            PlayerStatePacket incoming_player;
            deserialize_player_packet(&p_buf, &incoming_player);

            // Try find
            int client_index = -1;
            for (int i = 0; i < CLIENT_MAX; ++i) {
                if (clients[i].is_active &&
                    clients[i].address.sin_addr.s_addr == sender_addr.sin_addr.s_addr &&
                    clients[i].address.sin_port == sender_addr.sin_port) {
                        client_index = i;
                        break;
                    }
            }

            // Try insert
            if (client_index == -1) {
                for (int i = 0; i < CLIENT_MAX; ++i) {
                    if (!clients[i].is_active) {
                        clients[i].is_active = 1;
                        clients[i].address = sender_addr;
                        clients[i].last_seen_time = GetTime();
                        client_index = i;
                        break;
                    }
                }
            }

            if (client_index != -1) {
                clients[client_index].state = incoming_player;
                clients[client_index].last_seen_time = GetTime();
            }

            for (int i = 0; i < CLIENT_MAX; ++i) {
                if (clients[i].is_active) {
                    if ((GetTime() - clients[i].last_seen_time) > 5.0f) {
                        // Kick the player
                        printf("Player %s timed out and was kicked!\n", clients[i].state.name);
                        clients[i].is_active = 0;
                    }
                }
            }

            nb_clear(&p_buf);
        }

        nb_clear(&w_buf);

        world.num_players = 1;
        strncpy((char *)&world.names[0], (const char *)self.name, PLAYER_NAME_LEN_MAX + 1);
        world.positions[0] = self.position;

        for (int i = 0; i < CLIENT_MAX; ++i) {
            if (clients[i].is_active) {
                int p_index = world.num_players;
                int base = p_index * (PLAYER_NAME_LEN_MAX + 1);
                
                strncpy((char *)&world.names[base], (const char *)clients[i].state.name, PLAYER_NAME_LEN_MAX + 1);
                world.positions[p_index] = clients[i].state.position;

                world.num_players++;
            }
        }

        serialize_world_packet(&world, &w_buf);

        for (int i = 0; i < CLIENT_MAX; ++i) {
            if (clients[i].is_active) {
                send_buf_to(&sock, &clients[i].address, &w_buf);
            }
        }

        // DRAWING

        BeginDrawing();
            ClearBackground(RAYWHITE);

            BeginMode3D(*camera);
                DrawPlane((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector2) { 20.0f, 20.0f }, LIGHTGRAY); // Ground
                DrawGrid(20, 1.0f); // Grid

                for (int i = 0; i < world.num_players; ++i) {
                    DrawModel(cubeModel, world.positions[i], 1.0f, colors[i % 8]);
                }
            EndMode3D();
                
            for (int i = 0; i < world.num_players; ++i) {
                Vector3 labelPos3D = {
                    world.positions[i].x,
                    world.positions[i].y + 2.0f,
                    world.positions[i].z
                };

                Vector2 screenPos = GetWorldToScreen(labelPos3D, *camera);
                const char *playerName = (const char *)&world.names[i * (PLAYER_NAME_LEN_MAX + 1)];

                int fontSize = 20;
                int textWidth = MeasureText(playerName, fontSize);

                DrawText(
                    playerName,
                    (int)screenPos.x - (textWidth / 2),
                    (int)screenPos.y,
                    fontSize,
                    BLACK
                );
            }
                
            DrawText("Use arrow keys to move the player", 10, 10, 20, DARKGRAY);
        EndDrawing();
    }

    // EnableCursor();
    close_socket(&sock);
}
