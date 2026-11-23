/***************************************************************************//**
 * @file game.c
 * @brief Arkanoid kartya-oldali logika: gombok -> UART, UART -> kijelzo.
 *
 * @details
 *   A tenyleges jatek a Linux oldalon fut. Ez a modul:
 *     - a Linuxtol erkezo allapotsorokat ("S..\n", "V..\n", "T..\n", "M.\n")
 *       feldolgozza es a szegmenses LCD-n megjeleniti,
 *     - a ket nyomogombot figyeli, es lenyomasukkor vezerlo parancsot
 *       ('L' / 'R' / 'G') kuld a Linuxnak.
 ******************************************************************************/

#include "game.h"

#include "board.h"
#include "display.h"
#include "protocol.h"

#include <stdlib.h>
#include <string.h>

/*******************************************************************************
 *******************************   DEFINES   ***********************************
 ******************************************************************************/

/** @brief A beerkezo sor maximalis hossza (prefix + szam + lezaras). */
#define RX_LINE_MAX 16

/** @brief Gomblekerdezes gyakorisaga / autorepeat idokoze (ms). */
#define BUTTON_REPEAT_MS 90U

/*******************************************************************************
 ***************************  LOCAL VARIABLES   ********************************
 ******************************************************************************/

/** @brief A Linuxtol erkezo aktualis, meg nem lezart sor puffere. */
static char rx_line[RX_LINE_MAX];
static uint16_t rx_len = 0;

/** @brief Legutobb kijelzett jatekallas (hogy csak valtozaskor rajzoljunk). */
static uint32_t last_score = 0;
static uint32_t last_lives = 0;
static char last_state = PROTO_STATE_RUNNING;

/** @brief Gombok elozo allapota es a kovetkezo ismetles idopontja. */
static bool prev_left = false;
static bool prev_right = false;
static uint32_t next_repeat_left = 0;
static uint32_t next_repeat_right = 0;

/*******************************************************************************
 **************************   LOCAL FUNCTIONS   ********************************
 ******************************************************************************/

/***************************************************************************//**
 * @brief A felso alfanumerikus kijelzon megjeleniti az aktualis allapotot.
 * @details Allapottol fuggo rovid szoveg + az eletek szama.
 ******************************************************************************/
static void refresh_text(void)
{
  char buf[12];

  switch (last_state) {
    case PROTO_STATE_PAUSED:
      display_text("PAUSE");
      break;
    case PROTO_STATE_WIN:
      display_text("WIN");
      break;
    case PROTO_STATE_GAMEOVER:
      display_text("GAMEOVER");
      break;
    case PROTO_STATE_RUNNING:
    default:
      /* futas kozben az eleteket mutatjuk, pl. "LIFE 3" */
      strcpy(buf, "LIFE ");
      buf[5] = (char)('0' + (last_lives % 10U));
      buf[6] = '\0';
      display_text(buf);
      break;
  }
}

/***************************************************************************//**
 * @brief Egy teljes, '\n'-nel lezart sor feldolgozasa a protokoll szerint.
 * @param[in] line Null-terminalt sor (a lezaro '\n' mar nincs benne).
 ******************************************************************************/
static void process_line(const char *line)
{
  if (line[0] == '\0') {
    return;
  }

  char prefix = line[0];
  const char *value = line + 1;

  switch (prefix) {
    case PROTO_SCORE: {
      uint32_t score = (uint32_t)strtoul(value, NULL, 10);
      if (score != last_score) {
        last_score = score;
        display_score(score);
      }
    } break;

    case PROTO_LIVES: {
      uint32_t lives = (uint32_t)strtoul(value, NULL, 10);
      if (lives != last_lives) {
        last_lives = lives;
        refresh_text();
      }
    } break;

    case PROTO_LEVEL:
      /* a szintet jelen megjelenitesben nem kulon mutatjuk; ha kellene,
       * ide lehetne egy LCD szimbolumot vagy szoveget tenni */
      break;

    case PROTO_STATE: {
      char st = value[0];
      if (st != last_state) {
        last_state = st;
        refresh_text();
      }
    } break;

    default:
      /* ismeretlen prefix - figyelmen kivul hagyjuk */
      break;
  }
}

/*******************************************************************************
 **************************   GLOBAL FUNCTIONS   *******************************
 ******************************************************************************/

void game_init(void)
{
  rx_len = 0;
  last_score = 0;
  last_lives = 0;
  last_state = PROTO_STATE_RUNNING;

  prev_left = false;
  prev_right = false;
  next_repeat_left = 0;
  next_repeat_right = 0;
}

void game_handle_rx(uint8_t character)
{
  if (character == '\n') {
    /* sor vege: lezarjuk es feldolgozzuk */
    rx_line[rx_len] = '\0';
    process_line(rx_line);
    rx_len = 0;
  } else if (character == '\r') {
    /* kocsi-vissza karaktert eldobjuk */
  } else if (rx_len < RX_LINE_MAX - 1) {
    rx_line[rx_len++] = (char)character;
  } else {
    /* tul hosszu sor (zaj?): eldobjuk es ujrakezdjuk */
    rx_len = 0;
  }
}

void game_poll_buttons(uint32_t now)
{
  bool left = board_button_pressed(BOARD_BUTTON_LEFT);
  bool right = board_button_pressed(BOARD_BUTTON_RIGHT);

  /* --- bal gomb (PB0) --- */
  if (left) {
    /* lenyomas pillanata: azonnali parancs + repeat idozites inditasa */
    if (!prev_left) {
      board_write_byte(PROTO_MOVE_LEFT);
      next_repeat_left = now + BUTTON_REPEAT_MS;
    }
    /* nyomva tartas: idoszakos ismetles (folyamatos mozgatas) */
    else if ((int32_t)(now - next_repeat_left) >= 0) {
      board_write_byte(PROTO_MOVE_LEFT);
      next_repeat_left = now + BUTTON_REPEAT_MS;
    }
  }
  prev_left = left;

  /* --- jobb gomb (PB1) --- */
  if (right) {
    if (!prev_right) {
      board_write_byte(PROTO_MOVE_RIGHT);
      next_repeat_right = now + BUTTON_REPEAT_MS;
    } else if ((int32_t)(now - next_repeat_right) >= 0) {
      board_write_byte(PROTO_MOVE_RIGHT);
      next_repeat_right = now + BUTTON_REPEAT_MS;
    }
  }
  prev_right = right;

  /* --- mindket gomb egyszerre: labda / jatek inditasa --- */
  /* csak az egyuttes lenyomas pillanataban kuldunk 'G'-t, egyszer */
  static bool prev_both = false;
  bool both = left && right;
  if (both && !prev_both) {
    board_write_byte(PROTO_LAUNCH);
  }
  prev_both = both;
}
