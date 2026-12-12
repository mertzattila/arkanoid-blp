/// @file
/// @brief Soros port (UART) megnyitasa es allapotkuldes az STK3700 kartyanak.

#ifndef ARKANOID_SERIAL_H
#define ARKANOID_SERIAL_H

#include "game.h"

/// @brief Megnyitja es beallitja a soros eszkozt.
int serial_open(const char *device, int baud);
/// @brief Elkuldi az aktualis jatekallapotot a soros eszkoznek.
void serial_send_state(int fd, const game_t *game);

#endif
