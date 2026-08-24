# Ephemeral
Cross-platform FPS Co-op multiplayer game written in C with Raylib

## Build With

```bash
gcc ./src/main.c ./src/client.c ./src/server.c ./src/packet.c ./network/network.c ./network/netbuf/netbuf.c \
  -o ./build/test_game \
  -I/opt/homebrew/include \
  -L/opt/homebrew/lib \
  -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
```
