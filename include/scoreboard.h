#ifndef ARKANOID_SCOREBOARD_H
#define ARKANOID_SCOREBOARD_H

/* ===========================================================================
 *  Arkanoid - eredmenytabla (scoreboard)
 * ---------------------------------------------------------------------------
 *  Az eredmenyeket egy egyszeru szoveges allomanyban taroljuk soronkent:
 *    <pontszam> <jatekos neve>
 *  A fajlt a program olvassa (indulaskor es a tabla kiirasahoz) es irja
 *  (uj eredmeny mentesekor). Ez teljesiti a "regularis fajl irasa es
 *  olvasasa" valamint a "strukturalt adatmegjelenites" kovetelmenyt.
 * ===========================================================================
 */

#define SCORE_NAME_MAX  32  /* a jatekos nevenek max. hossza a tablaban */
#define SCORE_MAX_ROWS  64  /* ennyi eredmenyt tartunk nyilvan          */

typedef struct {
    unsigned score;
    char name[SCORE_NAME_MAX];
} score_entry_t;

/* uj eredmeny hozzaadasa a tablahoz es az allomany frissitese.
 * sikeres iras eseten 0, hiba eseten -1 a visszateresi ertek. */
int scoreboard_add(const char *path, const char *name, unsigned score);

/* az eredmenyek rendezett (csokkeno pontszam szerinti) kiirasa a stdout-ra,
 * szepen formazott, keretezett tablazatkent. */
void scoreboard_print(const char *path);

#endif /* ARKANOID_SCOREBOARD_H */
