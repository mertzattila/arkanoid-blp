#ifndef ARKANOID_GAME_H
#define ARKANOID_GAME_H

#include <stdbool.h>

#include "config.h"

/* ===========================================================================
 *  Arkanoid - jatekallapot es jateklogika
 * ---------------------------------------------------------------------------
 *  A jatekter egy BOARD_WIDTH x BOARD_HEIGHT meretu karakterrács. Van benne
 *  egy ut (paddle) a palya aljan, egy labda, es a felso reszen teglasorok.
 *  A labda pattog a falakrol es az utorol, a teglakat kiutve pontot szerzunk.
 * ===========================================================================
 */

/* a jatek lehetseges allapotai */
typedef enum {
    GS_READY,    /* indulasra kesz, labda az uton ul */
    GS_RUNNING,  /* fut a jatek                       */
    GS_PAUSED,   /* szuneteltetve                     */
    GS_WIN,      /* minden tegla kiutve               */
    GS_GAMEOVER  /* elfogytak az eletek               */
} game_state_t;

/*
 *  Teljes jatekallapot. A jatek logikaja tiszta: csak ezt a strukturat
 *  modositja, igy konnyen tesztelheto es ujrarajzolhato barmikor.
 */
typedef struct {
    game_state_t state;

    /* ut (paddle): a palya aljan vizszintesen mozog */
    int paddle_x;    /* az ut bal szelenek x koordinataja */
    int paddle_w;    /* az ut szelessege karakterben      */

    /* labda helyzete es sebessege (egesz koordinatakon lepked) */
    int ball_x, ball_y;
    int ball_dx, ball_dy;

    /* teglak: true = all meg a tegla, false = kiutve */
    bool bricks[MAX_BRICK_ROWS][MAX_BRICK_COLS];
    unsigned brick_rows;    /* ennyi sor van hasznalatban */
    unsigned brick_cols;    /* ennyi oszlop van hasznalatban */
    unsigned bricks_left;   /* hatralevo (meg allo) teglak szama */

    /* jatekallas */
    unsigned score;
    unsigned lives;
    unsigned level;

    bool dirty; /* true, ha valtozott az allapot es ujra kell rajzolni */
} game_t;

/* uj jatek inicializalasa a konfiguracio alapjan */
void game_init(game_t *g, const config_t *cfg);

/* az ut mozgatasa balra / jobbra (a palyan belul) */
void game_move_left(game_t *g);
void game_move_right(game_t *g);

/* a labda / jatek inditasa (READY vagy PAUSED allapotbol) */
void game_launch(game_t *g);

/* szuneteltetes be/ki kapcsolasa */
void game_toggle_pause(game_t *g);

/* egy jateklepes szamitasa (a labda mozgatasa, utkozesek). Akkor hivjuk,
 * amikor letelt a jatekora idozitoje. */
void game_tick(game_t *g, const config_t *cfg);

#endif /* ARKANOID_GAME_H */
