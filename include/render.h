/// @file
/// @brief Linuxos Arkanoid-modul.

#ifndef ARKANOID_RENDER_H
#define ARKANOID_RENDER_H

#include "game.h"

/// @brief Elokesziti a terminalt az interaktiv jatekhoz.
int render_start(void);
/// @brief Kirajzolja az aktualis jatekallapotot.
void render_draw(const game_t *game, const config_t *cfg);
/// @brief Visszaallitja a terminal beallitasait.
void render_stop(void);

#endif
