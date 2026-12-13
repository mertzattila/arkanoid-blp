/// @file
/// @brief Arkanoid jateklogika (uto, labda, teglak, utkozesek).

#include "game.h"
#include "protocol.h"

/// @brief Az uto fole helyezi a labdat es beallitja a kezdo iranyt.
static void reset_ball(game_t *game)
{
    game->paddle_x = (BOARD_WIDTH - PADDLE_WIDTH) / 2;
    game->x = game->paddle_x + PADDLE_WIDTH / 2;
    game->y = PADDLE_Y - 1;
    game->dx = 1;
    game->dy = -1;
}

/// @brief Inicializalja a jatek kezdoallapotat.
void game_init(game_t *game, const config_t *cfg)
{
    *game = (game_t){.state = READY, .lives = cfg->lives};
    for (int row = 0; row < cfg->rows; row++)
        for (int col = 0; col < BRICK_COLS; col++)
            game->bricks[row][col] = true;
    game->bricks_left = cfg->rows * BRICK_COLS;
    reset_ball(game);
}

/// @brief Feldolgoz egy vezerloparancsot.
bool game_command(game_t *game, const config_t *cfg, char command)
{
    switch (command) {
    case PROTO_MOVE_LEFT:
    case PROTO_MOVE_RIGHT: {
        if (game->state != READY && game->state != RUNNING)
            return false;
        int x = game->paddle_x + (command == PROTO_MOVE_LEFT ? -2 : 2);
        if (x < 1)
            x = 1;
        if (x > BOARD_WIDTH - 1 - PADDLE_WIDTH)
            x = BOARD_WIDTH - 1 - PADDLE_WIDTH;
        game->paddle_x = x;
        if (game->state == READY)
            game->x = x + PADDLE_WIDTH / 2;
        return true;
    }
    case PROTO_LAUNCH:
        if (game->state == WIN || game->state == GAME_OVER)
            game_init(game, cfg);
        else if (game->state == READY || game->state == PAUSED)
            game->state = RUNNING;
        else
            return false;
        return true;
    case PROTO_PAUSE:
        if (game->state == RUNNING)
            game->state = PAUSED;
        else if (game->state == PAUSED)
            game->state = RUNNING;
        else
            return false;
        return true;
    default:
        return false;
    }
}

/* A teglak x=2-tol indulnak: 3 karakter szeles egy tegla ("###") es 1 szokoz kozotte,
 * vagyis 4 oszloponkent ismetlodnek. Emiatt (x-2)/4 adja a tegla oszlopat,
 * (x-2)%4 < 3 pedig megmondja, hogy magan a teglan vagyunk-e (nem a kozotti resben). */
/// @brief Ellenorzi, hogy van-e tegla a megadott koordinatan.
bool game_has_brick(const game_t *game, const config_t *cfg, int x, int y)
{
    if (x < 2 || y < 1 || y > cfg->rows)
        return false;
    int col = (x - 2) / 4;
    return col < BRICK_COLS && (x - 2) % 4 < 3 && game->bricks[y - 1][col];
}

/// @brief Eltavolitja az eltalalt teglat es jovairja a pontot.
static bool hit_brick(game_t *game, const config_t *cfg, int x, int y)
{
    if (!game_has_brick(game, cfg, x, y))
        return false;
    game->bricks[y - 1][(x - 2) / 4] = false;
    game->bricks_left--;
    game->score += 10;
    return true;
}

/// @brief Lepteti a labdat es kezeli az utkozeseket.
bool game_step(game_t *game, const config_t *cfg)
{
    if (game->state != RUNNING)
        return false;

    int nx = game->x + game->dx;
    int ny = game->y + game->dy;
    if (nx == 0 || nx == BOARD_WIDTH - 1) {
        game->dx = -game->dx;
        nx = game->x;
    }
    if (ny == 0) {
        game->dy = 1;
        ny = game->y;
    }

    /* Tengelyenkenti utkozesvizsgalat (tunneling ellen):
     * mivel a labda atlosan lep (dx, dy), eloszor megnezzuk, hogy fuggolegesen (x, ny)
     * vagy vizszintesen (nx, y) utkozik-e teglaval. Csak ha egyik sem talalt, akkor
     * nezzuk az atlos sarokcellat (nx, ny) - igy nem tud "atcsuszni" ket tegla sarka kozt. */
    bool hit_y = ny != game->y && hit_brick(game, cfg, game->x, ny);
    bool hit_x = nx != game->x && hit_brick(game, cfg, nx, game->y);
    if (hit_y) {
        game->dy = -game->dy;
        ny = game->y;
    }
    if (hit_x) {
        game->dx = -game->dx;
        nx = game->x;
    }
    if (!hit_x && !hit_y && hit_brick(game, cfg, nx, ny)) {
        game->dx = -game->dx;
        game->dy = -game->dy;
        nx = game->x;
        ny = game->y;
    }

    /* Uto utkozes: ha lefele jon a labda es eleri az uto sorat az uto szelessegen belul,
     * visszapattan felfele. A ket szelen (elso/utolso 2 karakter) iranyt is lehet valtani. */
    if (ny == PADDLE_Y && game->dy > 0 &&
        nx >= game->paddle_x && nx < game->paddle_x + PADDLE_WIDTH) {
        game->dy = -1;
        ny = PADDLE_Y - 1;
        if (nx < game->paddle_x + 2)
            game->dx = -1;
        if (nx >= game->paddle_x + PADDLE_WIDTH - 2)
            game->dx = 1;
    }

    if (game->bricks_left == 0) {
        game->state = WIN;
    } else if (ny == BOARD_HEIGHT - 1) {
        game->lives--;
        if (game->lives == 0) {
            game->state = GAME_OVER;
        } else {
            reset_ball(game);
            game->state = READY;
        }
    } else {
        game->x = nx;
        game->y = ny;
    }
    return true;
}
