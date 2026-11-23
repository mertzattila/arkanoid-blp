#ifndef ARKANOID_SERIAL_H
#define ARKANOID_SERIAL_H

#include "game.h"

/* ===========================================================================
 *  Arkanoid - soros port kezelese (STK3700 kapcsolat)
 * ---------------------------------------------------------------------------
 *  "Linuxban minden fajl": a soros portot karakteres eszkozfajlkent nyitjuk
 *  meg, a kerettulajdonsagokat (sebesseg, 8N1) a termios2 struktura es az
 *  ioctl() rendszerhivas segitsegevel allitjuk be (lasd lab03).
 * ===========================================================================
 */

/* megnyitja es beallitja a soros portot (8 adatbit, nincs paritas, 1 stopbit).
 * visszateresi ertek: a megnyitott fajl leiroja, vagy hiba eseten -1. */
int serial_open(const char *dev, unsigned speed);

/* elkuldi a kartyanak az aktualis jatekallast (pontszam, eletek, szint,
 * allapot). A kartya ezt jeleniti meg a kijelzojen. */
void serial_send_state(int fd, const game_t *g);

/* feldolgozza a soros portrol beerkezett nyers byte-okat: a kartyarol erkezo
 * vezerlo parancsokat (balra/jobbra/inditas/szunet) a jatekra alkalmazza. */
void serial_handle_input(int fd, game_t *g);

#endif /* ARKANOID_SERIAL_H */
