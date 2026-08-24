#include "../network/network.h"
#include "packet.h"
#include "client.h"

#include <stdio.h>
#include <raylib.h>
#include <raymath.h>

void client(const char *server_ip, const int port) {
    Socket sock = create_client_udp_sock();
    struct sockaddr_in server_addr = get_server_address(server_ip, port);

    NetBuf p_buf, w_buf;
    
    PlayerStatePacket player = {
        .name = "Oompaloompa\0",
        .position = { 0.0f, 1.0f, 0.0f }
    };

    Camera3D camera = {
        .position = { player.position.x, player.position.y + 0.8f, player.position.z },
        .target = { player.position.x, player.position.y + 0.8f, player.position.z + 1.0f },
        .up = { 0.0f, 1.0f, 0.0f },
        .fovy = 90.0f,
        .projection = CAMERA_PERSPECTIVE
    };

    WorldStatePacket world = {
        .num_players = 1,
        .positions = { 0 },
    };

    Color colors[8] = { VIOLET, GREEN, BLUE, YELLOW, MAGENTA, RED, MAROON, GRAY };

    Mesh cube = GenMeshCube(0.5f, 1.0f, 0.5f); // Generate a cube mesh
    Model cubeModel = LoadModelFromMesh(cube); // Load model from mesh

    DisableCursor();
    
    while (!WindowShouldClose()) {
        // LOCAL UPDATE

        Vector3 forward = Vector3Subtract(camera.target, camera.position);
        forward.y = 0.0f;
        forward = Vector3Normalize(forward);

        Vector3 right = Vector3CrossProduct(forward, camera.up);
        right.y = 0.0f;
        right = Vector3Normalize(right);

        float speed = 0.1f;
        Vector3 movement = { 0 };

        if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) movement = Vector3Add(movement, forward);
        if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) movement = Vector3Subtract(movement, forward);
        if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) movement = Vector3Add(movement, right);
        if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) movement = Vector3Subtract(movement, right);

        if (Vector3Length(movement) > 0.0f) {
            movement = Vector3Normalize(movement);
            
            float moveX = movement.x * speed;
            float moveZ = movement.z * speed;

            player.position.x += moveX;
            player.position.z += moveZ;

            camera.target.x += moveX;
            camera.target.z += moveZ;
        }

        // CAMERA UPDATE

        Vector2 mouseDelta = GetMouseDelta();
        float lookSensitivity = 0.05f;

        UpdateCameraPro(&camera,
            (Vector3){ 0.0f, 0.0f, 0.0f },
            (Vector3){ mouseDelta.x * lookSensitivity, mouseDelta.y * lookSensitivity, 0.0f },
            0.0f
        );

        camera.position = (Vector3){ 
            player.position.x, 
            player.position.y + 0.8f, 
            player.position.z 
        };

        // NETWORKING
        
        nb_clear(&p_buf);
        serialize_player_packet(&player, &p_buf);
        send_buf_to(&sock, &server_addr, &p_buf);
        nb_clear(&w_buf);

        if (recv_buf_from(&sock, &server_addr, &w_buf)) {
            deserialize_world_packet(&w_buf, &world);
        }

        // DRAWING

        BeginDrawing();
            ClearBackground(RAYWHITE);
            BeginMode3D(camera);
                DrawPlane((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector2) { 20.0f, 20.0f }, LIGHTGRAY); // Ground
                DrawGrid(20, 1.0f); // Grid
                for (int i = 0; i < world.num_players; ++i) {
                    DrawModel(cubeModel, world.positions[i], 1.0f, colors[i % 8]);
                }
                // draw_player(&player);
                // DrawModel(rocks, (Vector3) { 10.0f, 0.0f, 10.0f }, 1.0f, RED);
            EndMode3D();
            
            for (int i = 0; i < world.num_players; ++i) {
                Vector3 labelPos3D = {
                    world.positions[i].x,
                    world.positions[i].y + 1.2f,
                    world.positions[i].z
                };

                Vector2 screenPos = GetWorldToScreen(labelPos3D, camera);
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

    EnableCursor();
    close_socket(&sock);
}
