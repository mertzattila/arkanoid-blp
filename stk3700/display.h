/// @file
/// @brief STK3700 firmware-modul.

/// ***********************************************************************/**
 * @file display.h
 * @brief Az STK3700 szegmenses LCD kezelese az Arkanoid jatekallashoz.
 ******************************************************************************/
#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

/// @brief A kijelzo inicializalasa.
void display_init(void);

/// @brief Az also numerikus kijelzon a pontszam megjelenitese.
/// @param[in] score Aktualis pontszam (0..9999-re korlatozva a kijelzon).
void display_score(uint32_t score);

/// @brief A felso alfanumerikus kijelzon egy rovid szoveg megjelenitese.
/// @param[in] text A kiirando sztring (max 7 karakter jelenik meg).
void display_text(const char *text);

#endif /* DISPLAY_H */
