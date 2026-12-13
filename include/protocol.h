/// @file
/// @brief Linux es STK3700 kozotti soros (UART) kommunikacios protokoll.

#ifndef ARKANOID_PROTOCOL_H
#define ARKANOID_PROTOCOL_H

/* ===========================================================================
 *  Arkanoid - Linux <-> STK3700 (Giant Gecko) soros protokoll
 * ---------------------------------------------------------------------------
 *  A Linux program es a mikrokontroller UART-on (soros porton) keresztul
 *  kommunikal. A protokoll szandekosan egyszeru: minden uzenet nehany
 *  ASCII karakter, hogy a mikrokontroller oldalon is trivialis legyen a
 *  feldolgozas (nincs szukseg keretezesre, CRC-re, allapotgepre).
 *
 *  Irany: STK3700  ->  Linux   (a kartya nyomogombjai / jatekallas kuldese)
 *  Irany: Linux    ->  STK3700  (a Linux oldali vezerles es a pontszam/allas
 *                                visszajelzese a kartya kijelzojere)
 *
 *  A kartyat es a Linux programot EGYSZERRE lehet iranyitani: barmelyik
 *  oldalrol erkezo "balra"/"jobbra" parancs mozgatja az utot.
 * ===========================================================================
 */

/* --- STK3700 -> Linux : vezerlo parancsok (a kartya ket nyomogombja) ------ */
#define PROTO_MOVE_LEFT   'L' /* ut mozgatasa balra  (PB0 nyomogomb) */
#define PROTO_MOVE_RIGHT  'R' /* ut mozgatasa jobbra (PB1 nyomogomb) */
#define PROTO_LAUNCH      'G' /* labda inditasa / jatek inditasa     */
#define PROTO_PAUSE       'P' /* jatek szuneteltetese                */

/* --- Linux -> STK3700 : a kartya kijelzojere kuldott informaciok ---------- */
/*
 *  Ezek a parancsok a kartya LCD-jere / LED-jeire iranyulnak. A pontszamot
 *  es a jatekallast a Linux kuldi, igy a kartyanak nem kell ismernie a
 *  jatek szabalyait, csak megjelenitenie az allapotot.
 *
 *  Formatum (sorvege '\n' karakterrel zarva):
 *    "S<szam>\n"  -> aktualis pontszam kiirasa a kijelzore
 *    "V<szam>\n"  -> hatralevo eletek szama
 *    "T<szam>\n"  -> aktualis szint (level)
 *    "M<betu>\n"  -> jatekallapot uzenet:
 *                      'R' = fut (running)
 *                      'P' = szunet (paused)
 *                      'W' = gyozelem (win)
 *                      'O' = jatek vege (game over)
 */
#define PROTO_SCORE       'S' /* "S<pontszam>\n"     */
#define PROTO_LIVES       'V' /* "V<eletek>\n"       */
#define PROTO_LEVEL       'T' /* "T<szint>\n"        */
#define PROTO_STATE       'M' /* "M<allapot betu>\n" */

/* a PROTO_STATE uzenet lehetseges allapot-betui */
#define PROTO_STATE_RUNNING   'R'
#define PROTO_STATE_PAUSED    'P'
#define PROTO_STATE_WIN       'W'
#define PROTO_STATE_GAMEOVER  'O'

#endif /* ARKANOID_PROTOCOL_H */
