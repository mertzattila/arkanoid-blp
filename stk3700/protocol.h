/// @file
/// @brief STK3700 firmware-modul.

/// ***********************************************************************/**
 * @file protocol.h
 * @brief Arkanoid - STK3700 <-> Linux soros (UART) protokoll.
 *
 * @details
 *   Ez a fajl SZO SZERINT megegyezik a Linux oldali protocol.h-val, hogy a
 *   ket oldal biztosan ugyanazt a protokollt hasznalja.
 *
 *   A Linux program es a mikrokontroller UART-on keresztul kommunikal. A
 *   protokoll szandekosan egyszeru: a kartyarol Linux fele egyetlen ASCII
 *   karakter megy parancsonkent, Linuxrol a kartya fele pedig '\n'-nel zart
 *   rovid sorok (prefix-betu + szam/betu).
 *
 *   Irany: STK3700 -> Linux  (a kartya nyomogombjai)
 *   Irany: Linux   -> STK3700 (a jatekallas a kartya kijelzojere)
 ******************************************************************************/
#ifndef ARKANOID_PROTOCOL_H
#define ARKANOID_PROTOCOL_H

/* --- STK3700 -> Linux : vezerlo parancsok (a kartya ket nyomogombja) ------ */
#define PROTO_MOVE_LEFT   'L' /* ut mozgatasa balra  (PB0 nyomogomb) */
#define PROTO_MOVE_RIGHT  'R' /* ut mozgatasa jobbra (PB1 nyomogomb) */
#define PROTO_LAUNCH      'G' /* labda inditasa / jatek inditasa     */
#define PROTO_PAUSE       'P' /* jatek szuneteltetese                */

/* --- Linux -> STK3700 : a kartya kijelzojere kuldott informaciok ---------- */
/*
 *  Formatum (sorvege '\n' karakterrel zarva):
 *    "S<szam>\n"  -> aktualis pontszam
 *    "V<szam>\n"  -> hatralevo eletek szama
 *    "T<szam>\n"  -> aktualis szint (level)
 *    "M<betu>\n"  -> jatekallapot uzenet (lasd PROTO_STATE_* alatt)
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
