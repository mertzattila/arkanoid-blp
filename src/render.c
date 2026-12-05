/// @file
/// @brief Linuxos Arkanoid-modul.

#include <stdio.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include "render.h"

#define RESET "\033[0m"
#define BLUE "\033[34m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define RED "\033[31m"

static struct termios original;

/// @brief Elokesziti a terminalt az interaktiv jatekhoz.
int render_start(void)
{
    if (tcgetattr(STDIN_FILENO, &original) < 0)
        return -1;

    struct termios terminal = original;
    /* A billentyu Enter es visszhang nelkul erkezik. */
    terminal.c_lflag &= ~(ICANON | ECHO);
    terminal.c_cc[VMIN] = 1;
    terminal.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &terminal) < 0)
        return -1;
    fputs("\033[?1049h\033[?25l\033[H\033[2J", stdout);
    return 0;
}

/// @brief Kirajzolja az aktualis jatekallapotot.
void render_draw(const game_t *game, const config_t *cfg)
{
    const char *states[] = {"INDITASRA KESZ", "FUT", "SZUNET", "GYOZELEM", "JATEK VEGE"};
    struct winsize size;
    fputs("\033[H", stdout);
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 &&
        size.ws_col > 0 && size.ws_row > 0 &&
        (size.ws_col < BOARD_WIDTH || size.ws_row < BOARD_HEIGHT + 2)) {
        printf("\033[J%.*s", (int)size.ws_col, "Nagyobb terminal kell: 42 x 18");
        fflush(stdout);
        return;
    }
    for (int y = 0; y < BOARD_HEIGHT; y++) {
        for (int x = 0; x < BOARD_WIDTH; x++) {
            if (x == 0 || x == BOARD_WIDTH - 1 || y == 0 || y == BOARD_HEIGHT - 1)
                fputs(BLUE "#" RESET, stdout);
            else if (x == game->x && y == game->y)
                fputs(YELLOW "O" RESET, stdout);
            else if (y == PADDLE_Y && x >= game->paddle_x &&
                     x < game->paddle_x + PADDLE_WIDTH)
                fputs(GREEN "=" RESET, stdout);
            else if (game_has_brick(game, cfg, x, y))
                fputs(RED "#" RESET, stdout);
            else
                putchar(' ');
        }
        putchar('\n');
    }
    printf("Pont: %d  Elet: %d  %s\033[K\n", game->score, game->lives, states[game->state]);
    fputs("a/d mozgas | SPACE start | p pause | q ki\033[J", stdout);
    fflush(stdout);
}

/// @brief Visszaallitja a terminal beallitasait.
void render_stop(void)
{
    tcsetattr(STDIN_FILENO, TCSANOW, &original);
    fputs(RESET "\033[?25h\033[?1049l", stdout);
    fflush(stdout);
}
