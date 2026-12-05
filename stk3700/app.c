/// @file
/// @brief STK3700 firmware-modul.

/// ***********************************************************************/**
 * @file app.c
 * @brief Felso szintu alkalmazas-fuggvenyek az Arkanoid kartya-oldalahoz.
 *
 * @details
 *   A super loop ket feladatot vegez folyamatosan, nem-blokkolo modon:
 *     1. feldolgozza a Linuxtol UART-on erkezo jatekallast (es kijelzi),
 *     2. figyeli a nyomogombokat es elkuldi a vezerlo parancsokat Linuxnak.
 ******************************************************************************/

#include "app.h"

#include "board.h"
#include "display.h"
#include "game.h"

/// @brief Inicializalja a kartya alkalmazasat.
void app_init(void)
{
  display_init();
  board_init();
  game_init();
}

/// @brief Feldolgozza a soros bemenetet es a gombok esemenyeit.
void app_process_action(void)
{
  /* 1. a Linuxtol erkezo osszes keszen allo karakter feldolgozasa */
  uint8_t character;
  while (board_read_char(&character)) {
    game_handle_rx(character);
  }

  /* 2. nyomogombok lekerdezese es vezerlo parancsok kuldese */
  game_poll_buttons(board_millis());
}
