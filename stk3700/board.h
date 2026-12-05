/// @file
/// @brief STK3700 firmware-modul.

/// ***********************************************************************/**
 * @file board.h
 * @brief Hardver absztrakcios reteg (HAL) az STK3700 (Giant Gecko) kartyahoz.
 *
 * @details
 *   Elvalasztja a hardver-specifikus regiszterbeallitasokat (GPIO, UART,
 *   nyomogombok, SysTick) a jatek logikajatol. Kezeli az aszinkron soros
 *   kommunikaciot es a globalis, nem-blokkolo idoalapot.
 *
 *   Ez a modul a tanszeki "Banánfa" minta HAL-jabol szarmazik, kiegeszitve
 *   a ket nyomogomb (PB0, PB1) kezelesevel, amire az Arkanoidnak szuksege van.
 ******************************************************************************/
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>

/// @brief A board_write() visszateresi ertekei.
typedef enum {
  BOARD_OK = 0,   /**< sikeres (vagy ures uzenet)        */
  BOARD_TX_FULL   /**< nincs eleg hely a TX korpufferben */
} BoardStatus;

/// @brief A ket nyomogomb azonositoja.
typedef enum {
  BOARD_BUTTON_LEFT = 0, /**< PB0 nyomogomb (bal)  */
  BOARD_BUTTON_RIGHT     /**< PB1 nyomogomb (jobb) */
} BoardButton;

/// @brief Az osszes periferia inicializalasa (GPIO, UART, gombok, SysTick).
void board_init(void);

/// @brief Rendszer uptime ezredmasodpercben.
uint32_t board_millis(void);

/// @brief Egy karakter kiolvasasa a UART RX korpufferbol (nem blokkolo).
/// @param[out] character A kiolvasott karakter, ha volt.
/// @return true, ha olvasott karaktert, false, ha ures a puffer.
bool board_read_char(uint8_t *character);

/// @brief Null-terminalt sztring sorbaallitasa aszinkron UART kuldesre.
/// @param[in] message A kuldendo sztring.
/// @return BOARD_OK siker eseten, BOARD_TX_FULL ha nincs eleg hely.
BoardStatus board_write(const char *message);

/// @brief Egyetlen byte kuldese UART-on (a board_write-ra epul).
/// @param[in] byte A kuldendo byte.
/// @return BOARD_OK siker eseten, BOARD_TX_FULL ha nincs eleg hely.
BoardStatus board_write_byte(uint8_t byte);

/// @brief Egy nyomogomb legutobbi lenyomas-esemenyenek kiolvasasa es torlese.
///
/// @details
///   A gombokat a "Simple Button" software component kezeli, a lenyomast egy
///   callback (sl_button_on_change) jegyzi fel. Ez a fuggveny megmondja, hogy
///   az utolso hivas ota volt-e lenyomas, es egyben torli is a jelzot (igy egy
///   lenyomast pontosan egyszer szolgal ki).
///
/// @param[in] button A lekerdezett gomb (BOARD_BUTTON_LEFT / _RIGHT).
/// @return true, ha a legutobbi hivas ota volt lenyomas.
bool board_button_take_press(BoardButton button);

#endif /* BOARD_H */
