# Ephemeral
Cross-platform FPS Co-op multiplayer game written in C with Raylib

## Build on macOS With

```bash
gcc ./src/main.c ./src/client.c ./src/server.c ./src/packet.c ./network/network.c ./network/netbuf/netbuf.c \
  -o ./build/game \
  -I/opt/homebrew/include \
  -L/opt/homebrew/lib \
  -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
```

## Build on Windows With

```bash
gcc ./src/main.c ./src/client.c ./src/server.c ./src/packet.c ./network/network.c ./network/netbuf.c -o ./build/game.exe -I C:\raylib\raylib\src -L C:\raylib\raylib\src -lraylib -lopengl32 -lgdi32 -lwinmm -lws2_32
```
