#include <string.h>
#include <sys/syslog.h>

#include "game.h"

/* ---------------------------------------------------------------------------
 *  Segedfuggveny: a teglak kirakasa az aktualis szinthez
 * ------------------------------------------------------------------------- */
static void game_setup_bricks(game_t *g) {
    g->bricks_left = 0;
    for (unsigned r = 0; r < g->brick_rows; r++) {
        for (unsigned c = 0; c < g->brick_cols; c++) {
            g->bricks[r][c] = true;
            g->bricks_left++;
        }
    }
}

/* ---------------------------------------------------------------------------
 *  Segedfuggveny: a labda es az ut alaphelyzetbe allitasa (uj elet)
 * ------------------------------------------------------------------------- */
static void game_reset_ball(game_t *g) {
    /* az ut a palya aljan, kozepre */
    g->paddle_x = (BOARD_WIDTH - g->paddle_w) / 2;

    /* a labda az ut tetejen ul, felfele es jobbra indul majd */
    g->ball_x = BOARD_WIDTH / 2;
    g->ball_y = BOARD_HEIGHT - 2;
    g->ball_dx = 1;
    g->ball_dy = -1;
}

/* ---------------------------------------------------------------------------
 *  Uj jatek inicializalasa
 * ------------------------------------------------------------------------- */
void game_init(game_t *g, const config_t *cfg) {
    memset(g, 0, sizeof(*g));

    g->paddle_w = 7;
    g->brick_rows = cfg->brick_rows;
    g->brick_cols = cfg->brick_cols;
    g->score = 0;
    g->lives = cfg->lives;
    g->level = 1;
    g->state = GS_READY;

    game_setup_bricks(g);
    game_reset_ball(g);

    g->dirty = true;
    syslog(LOG_INFO, "Uj jatek: %u sor x %u oszlop tegla, %u elet",
           g->brick_rows, g->brick_cols, g->lives);
}

/* ---------------------------------------------------------------------------
 *  Az ut mozgatasa
 * ------------------------------------------------------------------------- */
void game_move_left(game_t *g) {
    if (g->state != GS_RUNNING && g->state != GS_READY) {
        return;
    }

    g->paddle_x -= 2;
    if (g->paddle_x < 1) {
        g->paddle_x = 1;
    }

    /* READY allapotban a labda az uton ul, egyutt mozog vele */
    if (g->state == GS_READY) {
        g->ball_x = g->paddle_x + g->paddle_w / 2;
    }

    g->dirty = true;
}

void game_move_right(game_t *g) {
    if (g->state != GS_RUNNING && g->state != GS_READY) {
        return;
    }

    g->paddle_x += 2;
    if (g->paddle_x + g->paddle_w > BOARD_WIDTH - 1) {
        g->paddle_x = BOARD_WIDTH - 1 - g->paddle_w;
    }

    if (g->state == GS_READY) {
        g->ball_x = g->paddle_x + g->paddle_w / 2;
    }

    g->dirty = true;
}

/* ---------------------------------------------------------------------------
 *  A labda / jatek inditasa
 * ------------------------------------------------------------------------- */
void game_launch(game_t *g) {
    if (g->state == GS_READY || g->state == GS_PAUSED) {
        g->state = GS_RUNNING;
        g->dirty = true;
        syslog(LOG_DEBUG, "Jatek inditva / folytatva.");
    } else if (g->state == GS_WIN || g->state == GS_GAMEOVER) {
        /* vege utan az inditas nem csinal semmit: a main() dont a restartrol */
    }
}

/* ---------------------------------------------------------------------------
 *  Szunet be/ki
 * ------------------------------------------------------------------------- */
void game_toggle_pause(game_t *g) {
    if (g->state == GS_RUNNING) {
        g->state = GS_PAUSED;
        g->dirty = true;
    } else if (g->state == GS_PAUSED) {
        g->state = GS_RUNNING;
        g->dirty = true;
    }
}

/* ---------------------------------------------------------------------------
 *  Egy tegla kiutesenek vizsgalata a labda adott koordinatajan.
 *  Visszateresi ertek: true, ha tegla volt es kiutottuk.
 * ------------------------------------------------------------------------- */
static bool game_hit_brick(game_t *g, int x, int y) {
    /* a teglamezo a palya tetejen, az 1. sortol kezdodik.
     * egy tegla 3 karakter szeles + 1 karakter res, azaz 4 karakteres racs. */
    int top = 1;             /* elso teglasor y koordinataja */
    int brick_h = 1;         /* egy tegla magassaga */
    int brick_w = 4;         /* egy tegla + res szelessege   */
    int left = 2;            /* a teglamezo bal szele        */

    if (y < top || y >= top + (int)g->brick_rows * brick_h) {
        return false;
    }

    int row = (y - top) / brick_h;
    int col = (x - left) / brick_w;

    if (col < 0 || col >= (int)g->brick_cols) {
        return false;
    }
    /* a tegla 3 karakter szeles, a 4. a res - a resben nincs talalat */
    if ((x - left) % brick_w == brick_w - 1) {
        return false;
    }

    if (row >= 0 && row < (int)g->brick_rows && g->bricks[row][col]) {
        g->bricks[row][col] = false;
        g->bricks_left--;
        g->score += 10;
        return true;
    }

    return false;
}

/* ---------------------------------------------------------------------------
 *  Egy jateklepes (a labda mozgatasa + utkozesek)
 * ------------------------------------------------------------------------- */
void game_tick(game_t *g, const config_t *cfg) {
    if (g->state != GS_RUNNING) {
        return;
    }

    /* uj labdahelyzet a sebesseg alapjan */
    int nx = g->ball_x + g->ball_dx;
    int ny = g->ball_y + g->ball_dy;

    /* --- oldalfalak --- */
    if (nx <= 1) {
        nx = 1;
        g->ball_dx = -g->ball_dx;
    } else if (nx >= BOARD_WIDTH - 1) {
        nx = BOARD_WIDTH - 2;
        g->ball_dx = -g->ball_dx;
    }

    /* --- felso fal --- */
    if (ny <= 1) {
        ny = 1;
        g->ball_dy = -g->ball_dy;
    }

    /* --- teglak ---
     * A labda atlosan mozog (dx es dy egyszerre valtozik). Ha csak a vegso
     * (nx,ny) cellat neznenk, a labda "atugorhatna" egy teglat (tunneling),
     * es a kulso tegla helyett a belsot utne ki. Ezert tengelyenkent,
     * kulon vizsgaljuk a fuggoleges es a vizszintes erintkezest a labda
     * jelenlegi (ball_x, ball_y) pozicioja fele.
     *
     * - fuggoleges erintkezes: (ball_x, ny) cella  -> dy fordul
     * - vizszintes erintkezes: (nx, ball_y) cella  -> dx fordul
     * - ha egyik sem, de az atlos (nx,ny) cella tegla (sarok) -> mindketto fordul
     */
    bool hit_v = game_hit_brick(g, g->ball_x, ny);
    bool hit_h = game_hit_brick(g, nx, g->ball_y);

    if (hit_v) {
        g->ball_dy = -g->ball_dy;
        ny = g->ball_y; /* nem lepunk bele a teglaba */
    }
    if (hit_h) {
        g->ball_dx = -g->ball_dx;
        nx = g->ball_x; /* nem lepunk bele a teglaba */
    }

    /* sarok eset: sem fuggolegesen, sem vizszintesen nem volt tegla, de az
     * atlos cella igen - ekkor mindket iranyban visszafordulunk */
    if (!hit_v && !hit_h && game_hit_brick(g, nx, ny)) {
        g->ball_dx = -g->ball_dx;
        g->ball_dy = -g->ball_dy;
        nx = g->ball_x;
        ny = g->ball_y;
    }

    /* --- ut (paddle) --- */
    int paddle_y = BOARD_HEIGHT - 2;
    if (ny >= paddle_y && g->ball_dy > 0) {
        if (nx >= g->paddle_x && nx < g->paddle_x + g->paddle_w) {
            /* visszapattanas az utorol; a becsapodas helye befolyasolja a szoget */
            g->ball_dy = -1;
            int hit = nx - g->paddle_x;
            if (hit < g->paddle_w / 3) {
                g->ball_dx = -1;
            } else if (hit > (2 * g->paddle_w) / 3) {
                g->ball_dx = 1;
            }
            ny = paddle_y - 1;
        }
    }

    /* --- also fal: elet vesztese --- */
    if (ny >= BOARD_HEIGHT - 1) {
        if (g->lives > 0) {
            g->lives--;
        }
        syslog(LOG_INFO, "Elet elvesztve, hatralevo: %u", g->lives);

        if (g->lives == 0) {
            g->state = GS_GAMEOVER;
            g->dirty = true;
            syslog(LOG_NOTICE, "Jatek vege. Vegso pontszam: %u", g->score);
            return;
        }

        /* uj elet: labda alaphelyzetbe, varunk az ujrainditasra */
        game_reset_ball(g);
        g->state = GS_READY;
        g->dirty = true;
        return;
    }

    g->ball_x = nx;
    g->ball_y = ny;

    /* --- gyozelem: minden tegla kiutve --- */
    if (g->bricks_left == 0) {
        g->level++;
        g->score += 100; /* szint-bonusz */
        syslog(LOG_NOTICE, "Szint teljesitve! Uj szint: %u", g->level);

        /* kovetkezo szint: ujra kirakjuk a teglakat, a jatek gyorsul.
         * (a gyorsitast a main() oldja meg a speed_ms csokkentesevel,
         *  itt csak jelezzuk az uj szintet) */
        if (g->level > 3) {
            /* 3 szint utan gyozelem - rovid, jatszhato jatek */
            g->state = GS_WIN;
            g->dirty = true;
            return;
        }

        game_setup_bricks(g);
        game_reset_ball(g);
        g->state = GS_READY;
    }

    (void)cfg; /* a cfg-t a jovobeni bovitesekhez tartjuk meg a prototipusban */
    g->dirty = true;
}
