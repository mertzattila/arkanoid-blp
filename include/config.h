/// @file
/// @brief Jatekbeallitasok, palyakonstansok es konfiguracios fuggvenyek.

#ifndef ARKANOID_CONFIG_H
#define ARKANOID_CONFIG_H

#include <stdbool.h>

#define BOARD_WIDTH 42
#define BOARD_HEIGHT 16
#define MAX_BRICK_ROWS 10
#define BRICK_COLS 10
#define PLAYER_SIZE 32
#define DEVICE_SIZE 128

#define MIN_SPEED_MS 40
#define MAX_SPEED_MS 500
#define MIN_BAUD 9600
#define MAX_BAUD 921600

typedef struct {
    char device[DEVICE_SIZE];
    int baud;
    int speed_ms;
    int rows;
    int lives;
    char player[PLAYER_SIZE];
    bool scores_only;
    bool menu;
} config_t;

/// @brief Beallitja az alapertekeket es feldolgozza az inditasi kapcsolokat.
int config_parse(config_t *cfg, int argc, char **argv);
/// @brief A terminalmenuben modositja a jatek beallitasait.
int config_menu(config_t *cfg);

#endif
