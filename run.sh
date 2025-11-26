gcc main.c \
    -I/opt/homebrew/include \
    -L/opt/homebrew/lib \
    -lSDL3 \
    -lSDL3_ttf \
    -lSDL3_image \
    -lpng \
    -lz \
    -o paint

./paint