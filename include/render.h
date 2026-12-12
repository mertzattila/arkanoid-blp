/// @file
/// @brief Terminalos ANSI kirajzolas es nyers terminalmod kezelese.

#ifndef ARKANOID_RENDER_H
#define ARKANOID_RENDER_H

#include <stdbool.h>

#include "game.h"

/// @brief Elokesziti a terminalt az interaktiv jatekhoz.
int render_start(void);
/// @brief Kirajzolja az aktualis jatekallapotot es az STK3700 kapcsolat allapotat.
void render_draw(const game_t *game, const config_t *cfg, bool serial_ok);
/// @brief Visszaallitja a terminal eredeti beallitasait.
void render_stop(void);

#endif
