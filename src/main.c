#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <raylib.h>
// #include <pthread.h>

#include "./server.h"
#include "./client.h"

#include <raylib.h>

Camera3D camera = {
    .position = { 0.0f, 10.0f, 20.0f },
    .target = { 0.0f, 0.0f, 0.0f },
    .up = { 0.0f, 1.0f, 0.0f },
    .fovy = 45.0f,
    .projection = CAMERA_PERSPECTIVE
};

typedef enum {
    STATE_MENU,
    STATE_LOBBY,
    STATE_GAMEPLAY,
    STATE_EXIT,
} GameState;

typedef enum {
    ROLE_NONE,
    ROLE_HOST,
    ROLE_CLIENT,
} NetRole;

typedef struct {
    char *text;
    Rectangle rect;
    Color color;
} Button;

typedef struct {
    Rectangle bounds;
    char text[32];
    int letterCount;
    bool isActive;
} TextBox;

typedef struct {
    NetRole role;
    char ip[32];
    int port;
} MenuResult;

int center(int element, int center) {
    return (center / 2) - (element / 2);
}

void draw_button(Button button) {
    DrawRectangleRec(button.rect, button.color);
    DrawText(button.text, button.rect.x + center(MeasureText(button.text, 20), button.rect.width), button.rect.y + center(20, button.rect.height), 20, BLACK);
}

MenuResult run_menu(void) {
    MenuResult result = { .role = ROLE_NONE };

    Button host = {
        .text = "HOST A DESCENT",
        .rect = { (float)center(200, 800), 160.0f, 200.0f, 40.0f },
        .color = VIOLET,
    };

    Button join = {
        .text = "JOIN A DESCENT",
        .rect = { (float)center(200, 800), 220.0f, 200.0f, 40.0f },
        .color = YELLOW,
    };

    TextBox ipBox = {
        .bounds = { join.rect.x - 220, 280, 200, 40 },
        .text = "127.0.0.1",
        .letterCount = 9,
        .isActive = false,
    };

    TextBox portBox = {
        .bounds = { join.rect.x + 20, 280, 180, 40 },
        .text = "8080",
        .letterCount = 4,
        .isActive = false,
    };

    while (!WindowShouldClose()) {
        // --- INPUT & LOGIC ---
        
        // Handle mouse clicks for buttons and text boxes
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            Vector2 mouse = GetMousePosition();
            
            // Set text box active states
            ipBox.isActive = CheckCollisionPointRec(mouse, ipBox.bounds);
            portBox.isActive = CheckCollisionPointRec(mouse, portBox.bounds);

            // Check buttons
            if (CheckCollisionPointRec(mouse, host.rect)) {
                result.role = ROLE_HOST;
                result.port = atoi(portBox.text); // Allow hosting on custom port
                break; // Exit the menu loop
            } else if (CheckCollisionPointRec(mouse, join.rect)) {
                result.role = ROLE_CLIENT;
                strncpy(result.ip, ipBox.text, 31);
                result.port = atoi(portBox.text);
                break; // Exit the menu loop
            }
        }

        // Handle Text Typing
        TextBox *activeBox = NULL;
        if (ipBox.isActive) activeBox = &ipBox;
        else if (portBox.isActive) activeBox = &portBox;
        
        if (activeBox != NULL) {
            int key = GetCharPressed();
            while (key > 0) {
                if ((key >= 32) && (key <= 125) && (activeBox->letterCount < 31)) {
                    activeBox->text[activeBox->letterCount] = (char)key;
                    activeBox->text[activeBox->letterCount + 1] = '\0';
                    activeBox->letterCount++;
                }
                key = GetCharPressed();
            }

            if (IsKeyPressed(KEY_BACKSPACE) && activeBox->letterCount > 0) {
                activeBox->letterCount--;
                activeBox->text[activeBox->letterCount] = '\0';
            }
        }

        if (IsKeyPressed(KEY_TAB)) {
            ipBox.isActive = !ipBox.isActive;
            portBox.isActive = !portBox.isActive;
        }

        // --- DRAWING ---
        BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawText("Descention", center(MeasureText("Descention", 40), 800), 80, 40, BLACK);
            
            draw_button(host);
            draw_button(join);

            // Draw IP Box
            DrawText("IP Address", (int)ipBox.bounds.x, (int)ipBox.bounds.y - 20, 16, DARKGRAY);
            DrawRectangleRec(ipBox.bounds, LIGHTGRAY);
            DrawRectangleLinesEx(ipBox.bounds, 2, ipBox.isActive ? RED : DARKGRAY);
            DrawText(ipBox.text, (int)ipBox.bounds.x + 10, (int)ipBox.bounds.y + 10, 20, BLACK);

            // Draw Port Box
            DrawText("Port", (int)portBox.bounds.x, (int)portBox.bounds.y - 20, 16, DARKGRAY);
            DrawRectangleRec(portBox.bounds, LIGHTGRAY);
            DrawRectangleLinesEx(portBox.bounds, 2, portBox.isActive ? RED : DARKGRAY);
            DrawText(portBox.text, (int)portBox.bounds.x + 10, (int)portBox.bounds.y + 10, 20, BLACK);

        EndDrawing();
    }

    return result;
}

int main(int argc, char *argv[]) {
    InitWindow(800, 450, "Descention");
    SetTargetFPS(60);

    net_init();

    while (!WindowShouldClose()) {
        MenuResult choice = run_menu();
        if (choice.role == ROLE_HOST) {
            int port = choice.port > 0 ? choice.port : 8080;
            server(port, &camera);
        } else if (choice.role == ROLE_CLIENT) {
            client(choice.ip, choice.port);
        }
    }

    net_cleanup();

    CloseWindow();
}
