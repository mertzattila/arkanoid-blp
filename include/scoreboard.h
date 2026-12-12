/// @file
/// @brief Eredmenytabla (scoreboard.txt) mentese es rendezett kiirasa.

#ifndef ARKANOID_SCOREBOARD_H
#define ARKANOID_SCOREBOARD_H

/// @brief Hozzafuz egy eredmenyt az eredmenytabla fajljahoz.
int scoreboard_add(const char *name, int score);
/// @brief Kiirja a tiz legjobb mentett eredmenyt.
void scoreboard_print(void);

#endif
