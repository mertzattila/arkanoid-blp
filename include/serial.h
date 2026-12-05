#ifndef ARKANOID_SERIAL_H
#define ARKANOID_SERIAL_H

#include "game.h"

int serial_open(const char *device, int baud);
void serial_send_state(int fd, const game_t *game);

#endif
