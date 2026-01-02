#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include <time.h>
#include <stdbool.h>

#define MAX_LENGTH 100
#define WIDTH 40
#define HEIGHT 20
#define FRAME_DELAY 100000  // microseconds (~10 FPS)

typedef struct {
    int x, y;
} Point;

typedef struct {
    Point body[MAX_LENGTH];
    int length;
    int dx, dy;
} Snake;

typedef struct {
    Snake snake;
    Point food;
    int score;
    bool game_over;
    int width, height;
} Game;

static struct termios original_termios;

void setup_terminal(void) {
    tcgetattr(STDIN_FILENO, &original_termios);
    struct termios raw = original_termios;
    raw.c_lflag &= ~(ECHO | ICANON);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK);
}

void restore_terminal(void) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
}

void clear_screen(void) {
    printf("\033[2J");
    printf("\033[H");
}

void move_cursor(int row, int col) {
    printf("\033[%d;%dH", row, col);
}

void hide_cursor(void) {
    printf("\033[?25l");
}

void show_cursor(void) {
    printf("\033[?25h");
}

void spawn_food(Game *game);

void init_game(Game *game) {
    game->width = WIDTH;
    game->height = HEIGHT;
    game->score = 0;
    game->game_over = false;
    
    game->snake.length = 3;
    game->snake.body[0].x = WIDTH / 2;
    game->snake.body[0].y = HEIGHT / 2;
    game->snake.body[1].x = WIDTH / 2 - 1;
    game->snake.body[1].y = HEIGHT / 2;
    game->snake.body[2].x = WIDTH / 2 - 2;
    game->snake.body[2].y = HEIGHT / 2;
    
    game->snake.dx = 1;
    game->snake.dy = 0;
    
    srand(time(NULL));
    spawn_food(game);
}

void restart_game(Game *game) {
    game->score = 0;
    game->game_over = false;
    
    game->snake.length = 3;
    game->snake.body[0].x = WIDTH / 2;
    game->snake.body[0].y = HEIGHT / 2;
    game->snake.body[1].x = WIDTH / 2 - 1;
    game->snake.body[1].y = HEIGHT / 2;
    game->snake.body[2].x = WIDTH / 2 - 2;
    game->snake.body[2].y = HEIGHT / 2;
    
    game->snake.dx = 1;
    game->snake.dy = 0;
    
    spawn_food(game);
}

void spawn_food(Game *game) {
    bool valid = false;
    while (!valid) {
        game->food.x = rand() % game->width;
        game->food.y = rand() % game->height;
        valid = true;
        for (int i = 0; i < game->snake.length; i++) {
            if (game->snake.body[i].x == game->food.x &&
                game->snake.body[i].y == game->food.y) {
                valid = false;
                break;
            }
        }
    }
}

bool handle_input(Game *game) {
    char c;
    if (read(STDIN_FILENO, &c, 1) == 1) {
        if (c == 'q' || c == 'Q') {
            return false;
        }
        
        if (game->game_over) {
            if (c == 'r' || c == 'R') {
                restart_game(game);
                return true;
            }
            return true;
        }
        
        if (c == 'w' || c == 'W') {
            if (game->snake.dy != 1) {
                game->snake.dx = 0;
                game->snake.dy = -1;
            }
        } else if (c == 's' || c == 'S') {
            if (game->snake.dy != -1) {
                game->snake.dx = 0;
                game->snake.dy = 1;
            }
        } else if (c == 'a' || c == 'A') {
            if (game->snake.dx != 1) {
                game->snake.dx = -1;
                game->snake.dy = 0;
            }
        } else if (c == 'd' || c == 'D') {
            if (game->snake.dx != -1) {
                game->snake.dx = 1;
                game->snake.dy = 0;
            }
        }
    }
    return true;
}

void update_game(Game *game) {
    if (game->game_over) return;
    
    Point new_head;
    new_head.x = game->snake.body[0].x + game->snake.dx;
    new_head.y = game->snake.body[0].y + game->snake.dy;
    
    if (new_head.x < 0 || new_head.x >= game->width ||
        new_head.y < 0 || new_head.y >= game->height) {
        game->game_over = true;
        return;
    }
    
    for (int i = 0; i < game->snake.length; i++) {
        if (game->snake.body[i].x == new_head.x &&
            game->snake.body[i].y == new_head.y) {
            game->game_over = true;
            return;
        }
    }
    
    if (new_head.x == game->food.x && new_head.y == game->food.y) {
        game->score++;
        if (game->snake.length < MAX_LENGTH) {
            game->snake.length++;
        }
        spawn_food(game);
    } else {
        for (int i = game->snake.length - 1; i > 0; i--) {
            game->snake.body[i] = game->snake.body[i - 1];
        }
    }
    
    game->snake.body[0] = new_head;
}

void render_game(Game *game) {
    clear_screen();
    
    printf("\033[1;36m"); // Cyan for borders
    for (int i = 0; i < game->width + 2; i++) {
        printf("#");
    }
    printf("\n");
    
    for (int y = 0; y < game->height; y++) {
        printf("\033[1;36m#\033[0m");
        for (int x = 0; x < game->width; x++) {
            bool is_snake = false;
            bool is_head = false;
            bool is_food = false;
            
            if (x == game->food.x && y == game->food.y) {
                is_food = true;
            } else {
                for (int i = 0; i < game->snake.length; i++) {
                    if (game->snake.body[i].x == x && game->snake.body[i].y == y) {
                        is_snake = true;
                        if (i == 0) {
                            is_head = true;
                        }
                        break;
                    }
                }
            }
            
            if (is_head) {
                printf("\033[1;32m@\033[0m"); // Green head
            } else if (is_snake) {
                printf("\033[1;33mo\033[0m"); // Yellow body
            } else if (is_food) {
                printf("\033[1;31m*\033[0m"); // Red food
            } else {
                printf(" ");
            }
        }
        printf("\033[1;36m#\033[0m\n");
    }
    
    for (int i = 0; i < game->width + 2; i++) {
        printf("\033[1;36m#\033[0m");
    }
    printf("\n");
    
    printf("\033[1;37mScore: %d\033[0m\n", game->score);
    if (game->game_over) {
        printf("\033[1;31mGame Over! Press R to restart, Q to quit.\033[0m\n");
    } else {
        printf("\033[1;37mUse WASD to move, Q to quit\033[0m\n");
    }
    
    fflush(stdout);
}

int main(void) {
    Game game;
    
    setup_terminal();
    hide_cursor();
    
    atexit(restore_terminal);
    atexit(show_cursor);
    
    init_game(&game);
    
    bool running = true;
    while (running) {
        if (!handle_input(&game)) {
            break;
        }
        
        if (!game.game_over) {
            update_game(&game);
        }
        
        render_game(&game);
        usleep(FRAME_DELAY);
    }
    
    restore_terminal();
    show_cursor();
    clear_screen();
    
    return 0;
}

