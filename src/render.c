#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#include "render.h"

/* ---------------------------------------------------------------------------
 *  ANSI escape szekvenciak
 * ------------------------------------------------------------------------- */
#define ANSI_CLEAR   "\033[2J"     /* kepernyo torlese            */
#define ANSI_HOME    "\033[H"      /* kurzor a bal felso sarokba  */
#define ANSI_HIDE    "\033[?25l"   /* kurzor elrejtese            */
#define ANSI_SHOW    "\033[?25h"   /* kurzor megjelenitese        */
#define ANSI_RESET   "\033[0m"     /* szinek alaphelyzetbe        */
#define ANSI_EOL     "\033[K"      /* sor torlese a kurzortol a vegeig */

/* szinek a kulonbozo elemekhez */
#define C_FRAME   "\033[1;34m"     /* keret: kek          */
#define C_PADDLE  "\033[1;32m"     /* ut: zold            */
#define C_BALL    "\033[1;37m"     /* labda: feher        */
#define C_STATUS  "\033[1;36m"     /* allapotsor: cian    */

/* a teglasorok szinei soronkent valtakoznak (szivarvany) */
static const char *brick_colors[] = {
    "\033[1;31m", /* piros  */
    "\033[1;33m", /* sarga  */
    "\033[1;32m", /* zold   */
    "\033[1;36m", /* cian   */
    "\033[1;35m", /* magenta */
    "\033[1;34m", /* kek    */
};
#define NUM_BRICK_COLORS (sizeof(brick_colors) / sizeof(brick_colors[0]))

/* az eredeti terminalbeallitasok a visszaallitashoz */
static struct termios orig_termios;
static bool termios_saved = false;

/* ---------------------------------------------------------------------------
 *  Terminal elokeszitese: nyers (raw) mod
 * ------------------------------------------------------------------------- */
void render_init(void) {
    if (tcgetattr(STDIN_FILENO, &orig_termios) == 0) {
        termios_saved = true;

        struct termios raw = orig_termios;
        /* kanonikus mod es visszhang kikapcsolasa: a billentyuk azonnal,
         * Enter es kijelzes nelkul erkeznek a programhoz */
        raw.c_lflag &= ~(ICANON | ECHO);
        /* nem blokkolo olvasas: a read() azonnal visszater, ha nincs tobb
         * karakter (VMIN=0, VTIME=0). Igy a billentyu-feldolgozo ciklus nem
         * ragad be a read()-ben, a varakozast a poll() intezi. */
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
    }

    printf(ANSI_HIDE ANSI_CLEAR ANSI_HOME);
    fflush(stdout);
}

/* ---------------------------------------------------------------------------
 *  Terminal visszaallitasa
 * ------------------------------------------------------------------------- */
void render_restore(void) {
    if (termios_saved) {
        tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
    }
    printf(ANSI_SHOW ANSI_RESET ANSI_CLEAR ANSI_HOME);
    fflush(stdout);
}

/* ---------------------------------------------------------------------------
 *  A jatekter kirajzolasa egy karakteres pufferbe, majd egyben a kepernyore
 * ------------------------------------------------------------------------- */
void render_draw(const game_t *g) {
    /* a kurzort a bal felso sarokba visszuk, nem toroljuk a kepernyot
     * (igy nem villog ujrarajzolaskor) */
    printf(ANSI_HOME);

    /* --- felso keret --- */
    printf(C_FRAME);
    for (int x = 0; x < BOARD_WIDTH; x++) {
        putchar('#');
    }
    printf(ANSI_RESET ANSI_EOL "\n");

    /* --- jatekter soronkent --- */
    for (int y = 1; y < BOARD_HEIGHT - 1; y++) {
        printf(C_FRAME "#" ANSI_RESET);

        for (int x = 1; x < BOARD_WIDTH - 1; x++) {
            char drawn = ' ';
            const char *color = NULL;

            /* labda */
            if (x == g->ball_x && y == g->ball_y) {
                color = C_BALL;
                drawn = 'O';
            }
            /* ut */
            else if (y == BOARD_HEIGHT - 2 &&
                     x >= g->paddle_x && x < g->paddle_x + g->paddle_w) {
                color = C_PADDLE;
                drawn = '=';
            }
            /* teglak (a palya tetejen) */
            else {
                int top = 1;
                int brick_w = 4;
                int left = 2;
                int row = y - top;

                if (row >= 0 && row < (int)g->brick_rows &&
                    x >= left && (x - left) % brick_w != brick_w - 1) {
                    int col = (x - left) / brick_w;
                    if (col >= 0 && col < (int)g->brick_cols && g->bricks[row][col]) {
                        color = brick_colors[row % NUM_BRICK_COLORS];
                        drawn = '#';
                    }
                }
            }

            if (color != NULL) {
                printf("%s%c" ANSI_RESET, color, drawn);
            } else {
                putchar(drawn);
            }
        }

        printf(C_FRAME "#" ANSI_RESET ANSI_EOL "\n");
    }

    /* --- also keret --- */
    printf(C_FRAME);
    for (int x = 0; x < BOARD_WIDTH; x++) {
        putchar('#');
    }
    printf(ANSI_RESET ANSI_EOL "\n");

    /* --- allapotsor --- */
    const char *state_str = "";
    switch (g->state) {
    case GS_READY:    state_str = "KESZ (szokoz: inditas)"; break;
    case GS_RUNNING:  state_str = "FUT"; break;
    case GS_PAUSED:   state_str = "SZUNET"; break;
    case GS_WIN:      state_str = "GYOZELEM!"; break;
    case GS_GAMEOVER: state_str = "JATEK VEGE"; break;
    }

    printf(C_STATUS "Pont: %-6u  Elet: %-2u  Szint: %-2u  Allapot: %s" ANSI_RESET ANSI_EOL "\n",
           g->score, g->lives, g->level, state_str);

    render_help();
    fflush(stdout);
}

/* ---------------------------------------------------------------------------
 *  Rovid sugo a jatek ala
 * ------------------------------------------------------------------------- */
void render_help(void) {
    printf("\033[2m"
           "Iranyitas: [a]/[d] mozgas  [szokoz] inditas  [p] szunet  [q] kilepes"
           "\033[0m" ANSI_EOL "\n");
}
