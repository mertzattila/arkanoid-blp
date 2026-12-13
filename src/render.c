/// @file
/// @brief Szines terminalos megjelenites ANSI escape szekvenciakkal.

#include <stdio.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include "render.h"

/* ANSI szinkodok a palya elemeihez */
#define RESET "\033[0m"
#define BLUE "\033[34m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define RED "\033[31m"

/* Eltaroljuk az eredeti terminalbeallitasokat, hogy kilepeskor vissza tudjuk allitani. */
static struct termios original;

/// @brief Elokesziti a terminalt az interaktiv jatekhoz.
int render_start(void)
{
    if (tcgetattr(STDIN_FILENO, &original) < 0)
        return -1;

    struct termios terminal = original;
    /* Kikapcsoljuk a kanonikus modot (ne varjon Enterre) es az echo-t (ne irja ki
     * a lenyomott betuket a palyara). VMIN=1 mellett poll() utan azonnal jon a karakter. */
    terminal.c_lflag &= ~(ICANON | ECHO);
    terminal.c_cc[VMIN] = 1;
    terminal.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &terminal) < 0)
        return -1;

    /* ANSI inditas:
     *   \033[?1049h = alternativ kepernyopuffer (kilepeskor visszajon a regi terminal)
     *   \033[?25l   = kurzor elrejtese, ne villogjon rajzolas kozben
     *   \033[H\033[2J = kurzor bal felulre + kepernyo torlese */
    fputs("\033[?1049h\033[?25l\033[H\033[2J", stdout);
    return 0;
}

/// @brief Kirajzolja az aktualis jatekallapotot es az STK3700 allapotat.
void render_draw(const game_t *game, const config_t *cfg, bool serial_ok)
{
    const char *states[] = {"INDITASRA KESZ", "FUT", "SZUNET", "GYOZELEM", "JATEK VEGE"};
    struct winsize size;
    /* Nem toroljuk mindig az egesz kepernyot, csak visszaugrunk (1,1)-re es
     * felulirjuk a palyat - igy sokkal kevesbe villog a kep. */
    fputs("\033[H", stdout);

    /* TIOCGWINSZ ioctl-lal megnezzuk a terminal meretet; ha tul kicsi, szolunk,
     * hogy ne essen szet a palya sortoresek miatt. */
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

    /* \033[K torli a sor maradekat (ha rovidebb lett az allapotszoveg),
     * \033[J pedig a kep aljat tisztitja le. */
    printf("Pont:%d Elet:%d %s STK:%s\033[K\n",
           game->score, game->lives, states[game->state],
           serial_ok ? "OK" : "OFF");
    fputs("a/d/nyilak | SPACE start | p szunet | q ki\033[J", stdout);
    fflush(stdout);
}

/// @brief Visszaallitja a terminal eredeti beallitasait.
void render_stop(void)
{
    tcsetattr(STDIN_FILENO, TCSANOW, &original);
    /* Kurzor vissza (\033[?25h) es kilepes az alternativ kepernyobol (\033[?1049l). */
    fputs(RESET "\033[?25h\033[?1049l", stdout);
    fflush(stdout);
}
