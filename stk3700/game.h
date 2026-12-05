/// @file
/// @brief STK3700 firmware-modul.

/// ***********************************************************************/**
 * @file game.h
 * @brief Arkanoid kartya-oldali logika: gombok -> UART, UART -> kijelzo.
 *
 * @details
 *   A tenyleges jatek a Linux oldalon fut. A kartya feladata ketteos:
 *     1. a ket nyomogomb (PB0, PB1) lenyomasat vezerlo parancskent elkuldeni
 *        a Linux programnak (balra / jobbra mozgatas),
 *     2. a Linuxtol erkezo jatekallast (pontszam, eletek, szint, allapot)
 *        a szegmenses LCD-n megjeleniteni.
 ******************************************************************************/
#ifndef GAME_H
#define GAME_H

#include <stdint.h>

/// @brief A kartya-oldali logika inicializalasa.
void game_init(void);

/// @brief Egy, a Linuxtol UART-on erkezett karakter feldolgozasa.
/// @details A karaktereket soronkent gyujti ('\n' a sorvege), majd a teljes
///          sort ertelmezi a protokoll szerint es frissiti a kijelzot.
/// @param[in] character A beerkezett byte.
void game_handle_rx(uint8_t character);

/// @brief A nyomogombok lekerdezese es a vezerlo parancsok kuldese.
/// @details Nem-blokkolo: elindexeles (debounce) utan csak a gomb lenyomasanak
///          pillanataban kuld parancsot, nem ismetelget.
/// @param[in] now Aktualis rendszerido ms-ben (board_millis()).
void game_poll_buttons(uint32_t now);

#endif /* GAME_H */
