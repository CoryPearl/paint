// It has an array called mem which holds all pixel data, then it throws it all at this canvas array and then throws that at the renderer and boom stuff
// i understand it i swear

// TODO:
// - Fix resizing (maybe imposible)
// - Will undo and redo ever work idk

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "./includes/stb_image_write.h"
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_image/SDL_image.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 700

void draw_rect(SDL_Renderer *renderer, int x1, int y1, int x2, int y2) { // Simple draw a rect
    SDL_FRect filled = { x1, y1, x2, y2 };
    SDL_RenderFillRect(renderer, &filled);
}

void draw_rect_outline(SDL_Renderer *renderer, int x1, int y1, int x2, int y2) { // Simple draw an outline rect for rect tool
    SDL_FRect outline = { x1, y1, x2, y2 };
    SDL_RenderRect(renderer, &outline);
}

void set_color(SDL_Renderer *renderer, int r, int g, int b, int a){ // Set color without having to type out the dumbass SDL_SetRenderDrawColor
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
}

void draw_img(SDL_Renderer *renderer, SDL_Texture *texture, int x, int y, int tw, int th) { // Draw image with one line
    SDL_FRect dest = { x, y, tw, th };
    SDL_RenderTexture(renderer, texture, NULL, &dest);
}

char* get_desktop_path() { // Get path of desktop to save file to
    static char desktop_path[512];
    const char *home = getenv("HOME");
    
    if (home) {
        snprintf(desktop_path, sizeof(desktop_path), "%s/Desktop", home);
        return desktop_path;
    }
    
    return NULL;
}

unsigned char* extract_rgb_data(int **mem, int width, int height) { // Converting pixel data to format for image saver to use 
    int pixel_count = width * height;
    unsigned char *rgb_data = malloc(pixel_count * 3); // 3 bytes per pixel (RGB)
    
    if (!rgb_data) return NULL;
    
    int dst_index = 0;
    for (int i = 0; i < pixel_count; i++) {
        // Check if pixel is drawn (mem[i][0] == 1)
        if (mem[i][0] == 1) {
            rgb_data[dst_index++] = (unsigned char)mem[i][3]; // R
            rgb_data[dst_index++] = (unsigned char)mem[i][4]; // G
            rgb_data[dst_index++] = (unsigned char)mem[i][5]; // B
        } else {
            // White background for undrawn pixels
            rgb_data[dst_index++] = 255; // R
            rgb_data[dst_index++] = 255; // G
            rgb_data[dst_index++] = 255; // B
        }
    }
    
    return rgb_data;
}

// saving state to allow user to undo, disabled because it sucks
int ***save_state(int **mem, int ***saved_states, int new_count, int rows, int cols) {
    int ***new_saved_states = malloc(new_count * sizeof(int**));

    // for (int i = 0; i < new_count; i++) {
    //     new_saved_states[i] = malloc(rows * sizeof(int*));
    //     for (int r = 0; r < rows; r++) {
    //         new_saved_states[i][r] = malloc(cols * sizeof(int));
    //     }
    // }

    // // copy all old states
    // for (int i = 0; i < new_count -1; i++) {
    //     for (int j = 0; j < rows; j++) {
    //         memcpy(new_saved_states[i][j], saved_states[i][j], cols * sizeof(int));
    //     }
    // }

    // // copy newest mem
    // for (int r = 0; r < rows; r++) {
    //     memcpy(new_saved_states[new_count - 1][r], mem[r], cols * sizeof(int));
    // }

    // // free old saved_states
    // for (int i = 0; i < new_count - 1; i++) {
    //     for (int r = 0; r < rows; r++) {
    //         free(saved_states[i][r]);
    //     }
    //     free(saved_states[i]);
    // }
    // free(saved_states);

    return saved_states;
}

// Save 2D pixel array as PNG
int save_as_png(int **mem, int width, int height, const char *filename) { // Using rgb data from extract_rgb_data to save canvas as a png
    unsigned char *rgb_data = extract_rgb_data(mem, width, height);
    
    if (!rgb_data) {
        return 0; 
    }

    int result = stbi_write_png(filename, width, height, 3, rgb_data, width * 3);
    
    free(rgb_data);
    
    return result;
}

// Bresenham's line algorithm to draw line between two points
void draw_line_to_mem(int **mem, int width, int height, int x0, int y0, int x1, int y1, int pixels, int r, int g, int b, int a, int size) { // Drawing lines beetween points with this algorithm i dont really undertsnad
    // Distance on each axis
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);

    // Step direction (-1 or +1)
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;

    // Bresenham error term
    int err = dx - dy;

    // Start position
    int x = x0;
    int y = y0;

    while (true) {

        // Draw a square of size x size around the current pixel (line thickness)
        for (int ix = -size/2; ix <= size/2; ix++) {
            for (int iy = -size/2; iy <= size/2; iy++) {

                int nx = x + ix;            // thickened x pixel
                int ny = y + iy;            // thickened y pixel
                int index = ny * width + nx;

                // Bounds check + valid memory index
                if (nx >= 0 && nx < width && ny >= 0 && ny < height && index >= 0 && index < pixels) {
                    // Write pixel into mem
                    mem[index][0] = 1;  // pixel exists
                    mem[index][1] = nx; // x coord
                    mem[index][2] = ny; // y coord
                    mem[index][3] = r;  // red
                    mem[index][4] = g;  // green
                    mem[index][5] = b;  // blue
                    mem[index][6] = a;  // alpha
                }
            }
        }

        // Stop when we reach the end point
        if (x == x1 && y == y1)
            break;

        // Bresenham step logic
        int e2 = 2 * err;

        if (e2 > -dy) {  // move in x direction
            err -= dy;
            x += sx;
        }
        if (e2 < dx) {   // move in y direction
            err += dx;
            y += sy;
        }
    }
}

// Erase a line in memory
void erase_line_from_mem(int **mem, int width, int height, int x0, int y0, int x1, int y1, int pixels, int size) { // Again i dont understand this but it is using the same algorithm to erase (setting first bit of pixel data ot 0)
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;

    int x = x0;
    int y = y0;

    while (true) {
        for (int ix = -size/2; ix <= size/2; ix++) {
            for (int iy = -size/2; iy <= size/2; iy++) {
                int nx = x + ix;
                int ny = y + iy;
                int index = ny * width + nx;
                if (nx >= 0 && nx < width && ny >= 0 && ny < height && index >= 0 && index < pixels) {
                    mem[index][0] = 0; // erase
                }
            }
        }

        if (x == x1 && y == y1) break;

        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x += sx;
        }
        if (e2 < dx) {
            err += dx;
            y += sy;
        }
    }
}

void flood_fill(int **mem, int width, int height, int start_x, int start_y, int new_r, int new_g, int new_b, int new_a) { // Cluade wrote this pls dont be mad at me
    
    // Get the starting pixel index
    int start_index = start_y * width + start_x;
    
    // Bounds check
    if (start_x < 0 || start_x >= width || start_y < 0 || start_y >= height) {
        return;
    }
    
    // Get the original color at the starting position
    int orig_drawn = mem[start_index][0];
    int orig_r = mem[start_index][3];
    int orig_g = mem[start_index][4];
    int orig_b = mem[start_index][5];
    
    // If clicking on same color, don't fill
    if (orig_drawn == 1 && orig_r == new_r && orig_g == new_g && orig_b == new_b) {
        return;
    }
    
    // Create a simple stack for coordinates (using dynamic array)
    int max_stack = width * height;
    int *stack_x = malloc(max_stack * sizeof(int));
    int *stack_y = malloc(max_stack * sizeof(int));
    int stack_pos = 0;
    
    // Push starting position
    stack_x[stack_pos] = start_x;
    stack_y[stack_pos] = start_y;
    stack_pos++;
    
    // Process stack
    while (stack_pos > 0) {
        // Pop from stack
        stack_pos--;
        int x = stack_x[stack_pos];
        int y = stack_y[stack_pos];
        
        // Bounds check
        if (x < 0 || x >= width || y < 0 || y >= height) {
            continue;
        }
        
        int index = y * width + x;
        
        // Check if this pixel matches the original color
        int matches = 0;
        if (orig_drawn == 0 && mem[index][0] == 0) {
            // Both undrawn (white background)
            matches = 1;
        } else if (orig_drawn == 1 && mem[index][0] == 1 &&
                   mem[index][3] == orig_r && 
                   mem[index][4] == orig_g && 
                   mem[index][5] == orig_b) {
            // Both drawn with same color
            matches = 1;
        }
        
        if (!matches) {
            continue;
        }
        
        // Fill this pixel
        mem[index][0] = 1;
        mem[index][1] = x;
        mem[index][2] = y;
        mem[index][3] = new_r;
        mem[index][4] = new_g;
        mem[index][5] = new_b;
        mem[index][6] = new_a;
        
        // Add neighbors to stack (up, down, left, right)
        if (stack_pos + 4 < max_stack) {
            // Right
            if (x + 1 < width) {
                stack_x[stack_pos] = x + 1;
                stack_y[stack_pos] = y;
                stack_pos++;
            }
            // Left
            if (x - 1 >= 0) {
                stack_x[stack_pos] = x - 1;
                stack_y[stack_pos] = y;
                stack_pos++;
            }
            // Down
            if (y + 1 < height) {
                stack_x[stack_pos] = x;
                stack_y[stack_pos] = y + 1;
                stack_pos++;
            }
            // Up
            if (y - 1 >= 0) {
                stack_x[stack_pos] = x;
                stack_y[stack_pos] = y - 1;
                stack_pos++;
            }
        }
    }
    
    // Free the stack
    free(stack_x);
    free(stack_y);
}

void render_mem_to_texture(SDL_Texture *tex, int **mem, int width, int height) { // I have no fucking idea how this works chat gpt wrote it but im not complaining
    void *pixels;
    int pitch;

    SDL_LockTexture(tex, NULL, &pixels, &pitch);

    Uint32 *buf = (Uint32*)pixels;

    for (int i = 0; i < width * height; i++) {
        if (mem[i][0] == 1) {
            int r = mem[i][3];
            int g = mem[i][4];
            int b = mem[i][5];
            int a = mem[i][6];

            // buf[i] = (a<<24) | (b<<16) | (g<<8) | r; Why did chat gpt do this dumb shit
            buf[i] = (r<<24) | (g<<16) | (b<<8) | a;   // RGBA8888

        } else {
            buf[i] = 0xFFFFFFFF; // white
        }
    }

    SDL_UnlockTexture(tex);
}

int main() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow( // Creating the window
        "Cory Paints | FPS: ",
        WINDOW_WIDTH, WINDOW_HEIGHT, 0
        // SDL_WINDOW_RESIZABLE
        );

    SDL_SetWindowMinimumSize(window, 1000, 700); // Don't wanna mess up the GUI

    if (!window) { // If the window failed to init
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Variables for loop
    bool drawing = false;
    bool running = true;
    int mode = 0; // 0: Drawing, 1: Erasing, 2: Filling 3: Line, 4: Rect, 5: Circle
    int tool_size = 5;

    // Variables for memory realloc but turned off for now
    int width, height;
    int cols = 7;

    SDL_GetWindowSize(window, &width, &height);

    int pixels = width  * height;

    // Setting RGBA value for drawing
    int current_r = 227;
    int current_g = 34;
    int current_b = 53;
    int current_a = 255;

    int straight_line_x1, straight_line_y1, straight_line_x2, straight_line_y2; // For straight line tool
    bool line1_set = false;

    int **mem = malloc(pixels * sizeof(int*));

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {

            int i = y * width + x;   // pixel index

            mem[i] = calloc(7, sizeof(int));

            mem[i][0] = 0;
            mem[i][1] = x;   // x pos
            mem[i][2] = y;   // y pos

            // Start color (default canvas background)
            mem[i][3] = 255; // R
            mem[i][4] = 255; // G
            mem[i][5] = 255; // B
            mem[i][6] = 255; // A
        }
    }

    // int ***saved_states = NULL;
    // saved_states = save_state(mem, NULL, 1, pixels, 7);
    int state_count = 1;
    bool state_changed = false;

    int prev_x = -1, prev_y = -1; // To store mouse position data

    SDL_Event e;

    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL); // Time to render TS

    SDL_Texture *canvas = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, width, height); // So I can save pixel data to render faster and not draw a rectangle for every item in mem (4 fps)

    // Initilizing and setting font 
    TTF_Init();

    TTF_Font *font = TTF_OpenFont("assets/FingerPaint-Regular.ttf", 24);

    // Pre loading all image textures so I dont have to reload them in loop every time
    SDL_Texture *pencil_img, *eraser_img, *fill_img, *line_img, *rect_img, *circle_img, *plus_img, *minus_img, *save_img, *reset_img, *undo_img, *redo_img;

    pencil_img = IMG_LoadTexture(renderer, "./assets/pencil.png");
    eraser_img = IMG_LoadTexture(renderer, "./assets/eraser.png");
    fill_img = IMG_LoadTexture(renderer, "./assets/fill.png");
    line_img = IMG_LoadTexture(renderer, "./assets/line.png");
    rect_img = IMG_LoadTexture(renderer, "./assets/rect.png");
    circle_img = IMG_LoadTexture(renderer, "./assets/circle.png");
    plus_img = IMG_LoadTexture(renderer, "./assets/plus.png");
    minus_img = IMG_LoadTexture(renderer, "./assets/minus.png");
    save_img = IMG_LoadTexture(renderer, "./assets/save.png");
    reset_img = IMG_LoadTexture(renderer, "./assets/reset.png");
    undo_img = IMG_LoadTexture(renderer, "./assets/undo.png");
    redo_img = IMG_LoadTexture(renderer, "./assets/redo.png");

    //Setting starting cursor to Pencil
    SDL_Surface *pencil_cursor = IMG_Load("assets/pencil.png");
    int hotX = 0;   // X of the pencil tip in the image
    int hotY = 31;   // Y of the pencil tip
    SDL_Cursor *pencil = SDL_CreateColorCursor(pencil_cursor, hotX, hotY);
    SDL_DestroySurface(pencil_cursor);
    SDL_SetCursor(pencil);

    // Variables to track frames
    Uint64 last_time = SDL_GetTicks();
    int frames = 0;

    while (running) {
        // Draw white background
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderClear(renderer); // Clear renderer

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) { // Idk what this does it was in the boiler plate code but I image it makes sure that the loop stops when the window closes
                running = 0;
            }

            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                if ( e.button.x > 74) { // If the mouse position is not in the menu save the position and draw a dot
                    drawing = true;
                    prev_x = e.button.x;  // Set previous position
                    prev_y = e.button.y;

                    if (mode == 0){
                        draw_line_to_mem(mem, width, height, prev_x, prev_y, prev_x, prev_y, pixels, current_r, current_g, current_b, current_a, tool_size);
                        render_mem_to_texture(canvas, mem, width, height);

                        // saved_states = save_state(mem, saved_states, state_count + 1, pixels, 7);
                        // state_count++;
                    }
                    else if (mode == 3 || mode == 4 || mode == 5) {
                        if (!line1_set) {
                            straight_line_x1 = prev_x;
                            straight_line_y1 = prev_y;

                            line1_set = true;
                        } else {
                            straight_line_x2 = prev_x;
                            straight_line_y2 = prev_y;

                            line1_set = false;
                        }
                    }

                } else { // All the tool buttons and color pickers
                    int x = e.button.x;
                    int y = e.button.y;

                    if (5 <= x && x <= 35) {

                        if (height - 35 - 35 <= y && y <= height - 5 - 35) { // Pink
                            current_r = 255;
                            current_g = 43;
                            current_b = 234;
                        } 
                        else if (height - 70 - 35 <= y && y <= height - 40 - 35) { // Blue
                            current_r = 43;
                            current_g = 74;
                            current_b = 179;
                        }
                        else if (height - 105 - 35 <= y && y <= height - 75 - 35) { // Yellow
                            current_r = 255;
                            current_g = 244;
                            current_b = 38;
                        }
                        else if (height - 140 - 35 <= y && y <= height - 105 - 35) { // Red
                            current_r = 227;
                            current_g = 34;
                            current_b = 53;
                        }
                        else if (height - 35 <= y && y <= height - 5) { // white
                            current_r = 255;
                            current_g = 255;
                            current_b = 255;
                        } 
                        
                        else if (height - 175 - 35 <= y && height - 135 - 35>= y) {
                            // Save
                            char filepath[600];
                            char *desktop = get_desktop_path();

                            snprintf(filepath, sizeof(filepath), "%s/my_painting.png", desktop);
                            save_as_png(mem, width, height, filepath);
                        }
                        else if (5 <= y && 35 >= y) { // Drawing
                            mode = 0;

                            SDL_Surface *cursor_surf = IMG_Load("assets/pencil.png");
                            int hotX = 0, hotY = 31;
                            SDL_Cursor *cursor = SDL_CreateColorCursor(cursor_surf, hotX, hotY);
                            SDL_DestroySurface(cursor_surf);
                            SDL_SetCursor(cursor);
                        }
                        else if (40 <= y && 75 >= y) { // Fill
                            mode = 2;

                            SDL_Surface *cursor_surf = IMG_Load("assets/fill.png");
                            int hotX = 0, hotY = 22;
                            SDL_Cursor *cursor = SDL_CreateColorCursor(cursor_surf, hotX, hotY);
                            SDL_DestroySurface(cursor_surf);
                            SDL_SetCursor(cursor);
                        }
                        else if (80 <= y && 105 >= y) { // Rect
                            mode = 4;

                            SDL_Surface *cursor_surf = IMG_Load("assets/rect.png");
                            int hotX = 16, hotY = 16;
                            SDL_Cursor *cursor = SDL_CreateColorCursor(cursor_surf, hotX, hotY);
                            SDL_DestroySurface(cursor_surf);
                            SDL_SetCursor(cursor);
                        }
                        else if (110 <= y && 145 >= y) {
                            if (tool_size != 50) {
                                tool_size++;
                            }
                        }

                        //disabled cuz it sucks
                        else if (180 <= y && 210 >= y) { // undo
                            // if (state_count > 1) {
                            //     // Go back one state
                            //     state_count--;
                            //     int prev_state = state_count - 1;
                                
                            //     // Copy previous state into mem
                            //     for (int r = 0; r < pixels; r++) {
                            //         memcpy(mem[r], saved_states[prev_state][r], cols * sizeof(int));
                            //     }
                                
                            //     render_mem_to_texture(canvas, mem, width, height);
                            // }
                        }

                    } 

                    else if (40 <= x && x <= 70) {
                        if (height - 35 - 35 <= y && y <= height - 5 - 35) { // Black
                            current_r = 1;
                            current_g = 1;
                            current_b = 1;
                        } 
                        else if (height - 70 - 35 <= y && y <= height - 40 - 35) { // Purple
                            current_r = 115;
                            current_g = 35;
                            current_b = 219;
                        }
                        else if (height - 105 - 35 <= y && y <= height - 75 - 35) { // Green
                            current_r = 75;
                            current_g = 235;
                            current_b = 61;
                        }
                        else if (height - 140 - 35 <= y && y <= height - 105 - 35) { // Orange
                            current_r = 255;
                            current_g = 156;
                            current_b = 18;
                        }
                        else if (height - 175 - 35 <= y && height - 135 - 35 >= y) { // clear
                            pixels = width * height;

                            for (int i = 0; i < pixels; i++) {
                                // mem[i] = calloc(cols, sizeof(int));
                                // for (int j = 0; j < 7; j++){
                                //     mem[i][j] = 0;
                                // }
                                mem[i][0] = 0;
                                mem[i][1] = x;   // x pos
                                mem[i][2] = y;   // y pos

                                mem[i][3] = 255; // R
                                mem[i][4] = 255; // G
                                mem[i][5] = 255; // B
                                mem[i][6] = 255; // A
                            }
                            render_mem_to_texture(canvas, mem, width, height);

                            // saved_states = save_state(mem, saved_states, state_count + 1, pixels, 7);
                            // state_count++;

                        }
                        else if (5 <= y && y <= 35) { // Erasing
                            mode = 1;

                            SDL_Surface *cursor_surf = IMG_Load("assets/eraser.png");
                            int hotX = 0, hotY = 29;
                            SDL_Cursor *cursor = SDL_CreateColorCursor(cursor_surf, hotX, hotY);
                            SDL_DestroySurface(cursor_surf);
                            SDL_SetCursor(cursor);
                        }
                        else if (40 <= y && 75 >= y) { // Line
                            mode = 3;

                            SDL_Surface *cursor_surf = IMG_Load("assets/line.png");
                            int hotX = 0, hotY = 31;
                            SDL_Cursor *cursor = SDL_CreateColorCursor(cursor_surf, hotX, hotY);
                            SDL_DestroySurface(cursor_surf);
                            SDL_SetCursor(cursor);
                        }
                        else if (80 <= y && 105 >= y) { // Circle
                            mode = 5;

                            SDL_Surface *cursor_surf = IMG_Load("assets/circle.png");
                            int hotX = 16, hotY = 16;
                            SDL_Cursor *cursor = SDL_CreateColorCursor(cursor_surf, hotX, hotY);
                            SDL_DestroySurface(cursor_surf);
                            SDL_SetCursor(cursor);
                        }
                        else if (110 <= y && 145 >= y) {
                            if (tool_size != 1) {
                                tool_size--;
                            }
                        }
                    }
                }
            }

            if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) { // Turn off drawing mode and set mouse position to -1 (nothing)
                drawing = false;
                prev_x = prev_y = -1;
                state_changed = false;
            }

           if (e.type == SDL_EVENT_WINDOW_RESIZED) { // Resize canvas memor on resize but disabled for now because it was tweaking
                int newW = e.window.data1;
                int newH = e.window.data2;
                int old_pixels = pixels;
                int new_pixels = newW * newH;

                int **tmp = realloc(mem, new_pixels * sizeof(int*));
                mem = tmp;

                /* allocate new rows when growing */
                if (new_pixels > old_pixels) {
                    for (int i = old_pixels; i < new_pixels; i++) {
                        mem[i] = calloc(cols, sizeof(int));
                    }
                }

                /* free extra rows when shrinking */
                if (new_pixels < old_pixels) {
                    for (int i = new_pixels; i < old_pixels; i++) {
                        free(mem[i]);
                    }
                }

                pixels = new_pixels;
                width  = newW;
                height = newH;
            }

            if (drawing) { // I know this is an if statement that could be elsewhere but it makes it easier for me so if you don't like it oh well
                if (drawing && e.type == SDL_EVENT_MOUSE_MOTION && mode == 0 || mode == 1) {
                    int x = e.motion.x;
                    int y = e.motion.y;

                    if (x > 74) { // Ignore toolbar area
                        if (prev_x != -1 && prev_y != -1) {
                            if (mode == 0) {
                                draw_line_to_mem(mem, width, height, prev_x, prev_y, x, y, pixels, current_r, current_g, current_b, current_a, tool_size);
                                render_mem_to_texture(canvas, mem, width, height);
                                
                            } else if (mode == 1) {
                                erase_line_from_mem(mem, width, height, prev_x, prev_y, x, y, pixels, tool_size);
                                render_mem_to_texture(canvas, mem, width, height);
                            }
                        }

                        prev_x = x;
                        prev_y = y;
                    }
                } else if (mode == 2) { // fill
                    int x = e.button.x;
                    int y = e.button.y;
                    
                    if (x > 74) {
                        flood_fill(mem, width, height, x, y, current_r, current_g, current_b, current_a);
                        render_mem_to_texture(canvas, mem, width, height);

                        // saved_states = save_state(mem, saved_states, state_count + 1, pixels, 7);
                        // state_count++;
                    }

                } else if (mode == 3 && !line1_set) {
                    draw_line_to_mem(mem, width, height, straight_line_x1, straight_line_y1, straight_line_x2, straight_line_y2, pixels, current_r, current_g, current_b, current_a, tool_size);
                    render_mem_to_texture(canvas, mem, width, height);

                    // saved_states = save_state(mem, saved_states, state_count + 1, pixels, 7);
                    // state_count++;
                } else if (mode == 4 && !line1_set) {
                    // It draws a square i promise

                    draw_line_to_mem(mem, width, height, straight_line_x1, straight_line_y1, straight_line_x2, straight_line_y1, pixels, current_r, current_g, current_b, current_a, tool_size); // top line
                    draw_line_to_mem(mem, width, height, straight_line_x1, straight_line_y2, straight_line_x2, straight_line_y2, pixels, current_r, current_g, current_b, current_a, tool_size); // bottom line
                    draw_line_to_mem(mem, width, height, straight_line_x1, straight_line_y1, straight_line_x1, straight_line_y2, pixels, current_r, current_g, current_b, current_a, tool_size); // left line
                    draw_line_to_mem(mem, width, height, straight_line_x2, straight_line_y1, straight_line_x2, straight_line_y2, pixels, current_r, current_g, current_b, current_a, tool_size); // right line

                    render_mem_to_texture(canvas, mem, width, height);

                    // saved_states = save_state(mem, saved_states, state_count + 1, pixels, 7);
                    // state_count++;
                } else if (mode == 5 && !line1_set) {
                    // I know this id dogshit but at least it makes an elipse...

                    int r_x = abs(straight_line_x2 - straight_line_x1) / 2;
                    int r_y = abs(straight_line_y2 - straight_line_y1) / 2;

                    int center_x = (straight_line_x1 + straight_line_x2) / 2;
                    int center_y = (straight_line_y1 + straight_line_y2) / 2;

                    int res = 1000;

                    for (int i = 0; i < res; i++) {
                        float angle = 2.0f * M_PI * i / res;
                        int x = center_x + (int)(r_x * cos(angle));
                        int y = center_y + (int)(r_y * sin(angle));

                        draw_line_to_mem(mem, width, height, x, y, x, y, pixels, current_r, current_g, current_b, current_a, tool_size);
                    }

                    render_mem_to_texture(canvas, mem, width, height);

                    // saved_states = save_state(mem, saved_states, state_count + 1, pixels, 7);
                    // state_count++;

                }
            }
        }

        // Slow as fuck
        // for (int i = 0; i < pixels; i++){
        //     if (mem[i][0] == 1) {
        //         set_color(renderer, mem[i][3], mem[i][4], mem[i][5], mem[i][6]);
        //         draw_rect(renderer, mem[i][1], mem[i][2], 2, 2);
        //     }
        // }

        // Really fast
        SDL_RenderTexture(renderer, canvas, NULL, NULL); // Rendering all pixels to screen

        set_color(renderer, 66, 66, 66, 255); // Drawing the background for left tool bar
        draw_rect(renderer, 0, 0, 75, height);

        // Drawing all tools to screen
        draw_img(renderer, pencil_img, 5, 5, 30, 30);
        draw_img(renderer, eraser_img, 40, 5, 30, 30);
        draw_img(renderer, fill_img, 5, 40, 30, 30);
        draw_img(renderer, line_img, 40, 40, 30, 30);
        draw_img(renderer, rect_img, 5, 75, 30, 30);
        // draw_img(renderer, undo_img, 5, 180, 30, 30);
        // draw_img(renderer, redo_img, 40, 180, 30, 30);
        draw_img(renderer, circle_img, 40, 75, 30, 30);
        draw_img(renderer, plus_img, 5, 110, 30, 30);
        draw_img(renderer, minus_img, 40, 110, 30, 30);
        draw_img(renderer, save_img, 5, height - 35 * 5 - 35, 30, 30);
        draw_img(renderer, reset_img, 40, height - 35 * 5 - 35, 30, 30);

        SDL_Color textColor = {0, 0, 0, 255}; // White

        // Render "Size: "
        // SDL_Surface *size_text_surface = TTF_RenderText_Blended( font, "Size: ", 6, textColor);

        // SDL_Texture *size_text_texture = SDL_CreateTextureFromSurface(renderer, size_text_surface);
        // SDL_DestroySurface(size_text_surface);

        // float size_text_width, size_text_height;
        // SDL_GetTextureSize(size_text_texture, &size_text_width, &size_text_height);

        // SDL_FRect size_text_rect = { 5, 145, size_text_width / 2, size_text_height / 2 };

        // SDL_RenderTexture(renderer, size_text_texture, NULL, &size_text_rect);

        // SDL_DestroyTexture(size_text_texture);

        // Render the size of drawing display
        char size_num[64];
        sprintf(size_num, "%ipx", tool_size);

        SDL_Surface *size_num_surface = TTF_RenderText_Blended( font, size_num, 0, textColor);

        SDL_Texture *size_num_texture = SDL_CreateTextureFromSurface(renderer, size_num_surface);
        SDL_DestroySurface(size_num_surface);

        float size_num_width, size_num_height;
        SDL_GetTextureSize(size_num_texture, &size_num_width, &size_num_height);

        SDL_FRect size_num_rect = { 5, 140, size_num_width, size_num_height };

        SDL_RenderTexture(renderer, size_num_texture, NULL, &size_num_rect);

        SDL_DestroyTexture(size_num_texture);

        // Render the boxes for color selector
        // Colors: Red Orange Yellow Green Blue Purple Pink Black
        set_color(renderer, 0, 0, 0, 255); // Black
        draw_rect(renderer, 40, height - 35 - 35, 30, 30 );
        set_color(renderer, 255, 43, 234, 255); // Pink
        draw_rect(renderer, 5, height - 35 - 35, 30, 30 );
        set_color(renderer, 115, 35, 219, 255); // Purple
        draw_rect(renderer, 40, height - 35 * 2 - 35, 30, 30 );
        set_color(renderer, 43, 74, 179, 255); // Blue
        draw_rect(renderer, 5, height - 35 * 2 - 35, 30, 30 );
        set_color(renderer, 75, 235, 61, 255); // Green
        draw_rect(renderer, 40, height - 35 * 3 - 35, 30, 30 );
        set_color(renderer, 255, 244, 38, 255); // Yellow
        draw_rect(renderer, 5, height - 35 * 3 - 35, 30, 30 );
        set_color(renderer, 255, 156, 18, 255); // Orange
        draw_rect(renderer, 40, height - 35 * 4 - 35, 30, 30 );
        set_color(renderer, 227, 34, 53, 255); // Red
        draw_rect(renderer, 5, height - 35 * 4 - 35, 30, 30 );
        set_color(renderer, 255, 255, 255, 255); // white
        draw_rect(renderer, 5, height - 35, 30, 30 );

        SDL_RenderPresent(renderer); // Draw everything hellll yea

        // Updating frames to display FPS (for testing but it's also cool)
        frames++;
        Uint64 now = SDL_GetTicks();
        if (now - last_time >= 250) {
            float fps = frames * 1000.0f / (now - last_time);

            char title[32];
            snprintf(title, sizeof(title), "Cory Paints | FPS: %.1f", fps);
            SDL_SetWindowTitle(window, title);

            frames = 0;
            last_time = now;
        }

        // SDL_Delay(4); // No need for fps cap we goin crazy

    }

    // Free all the memory so this bitch ass computer dosnt leak memory all over the place
    for (int i = 0; i < pixels; i++) free(mem[i]);
    free(mem);
    // for (int s = 0; s < state_count; s++) {
    //     for (int r = 0; r < pixels; r++) {
    //         free(saved_states[s][r]);
    //     }
    //     free(saved_states[s]);
    // }
    // free(saved_states);

    SDL_DestroyTexture(pencil_img);
    SDL_DestroyTexture(eraser_img);
    SDL_DestroyTexture(fill_img);
    SDL_DestroyTexture(line_img);
    SDL_DestroyTexture(rect_img);
    SDL_DestroyTexture(circle_img);
    SDL_DestroyTexture(plus_img);
    SDL_DestroyTexture(minus_img);
    SDL_DestroyTexture(save_img);
    SDL_DestroyTexture(reset_img);
    SDL_DestroyTexture(undo_img);
    SDL_DestroyTexture(redo_img);
    TTF_CloseFont(font);
    SDL_DestroyCursor(pencil);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();

    return 0;
}