/// @file
/// @brief Eredmenytabla (scoreboard.txt) fajlkezeles es top 10 rendezes.

#include <stdio.h>
#include <string.h>

#include "config.h"
#include "scoreboard.h"

#define SCORE_FILE "scoreboard.txt"
#define TOP_SCORES 10

typedef struct {
    int score;
    char name[PLAYER_SIZE];
} score_t;

/// @brief Hozzafuz egy eredmenyt az eredmenytabla fajljahoz.
int scoreboard_add(const char *name, int score)
{
    FILE *file = fopen(SCORE_FILE, "a");
    if (!file)
        return -1;
    int written = fprintf(file, "%d %s\n", score, name);
    int closed = fclose(file);
    return written < 0 || closed != 0 ? -1 : 0;
}

/// @brief Kiirja a tiz legjobb mentett eredmenyt.
void scoreboard_print(void)
{
    FILE *file = fopen(SCORE_FILE, "r");
    score_t best[TOP_SCORES];
    int count = 0;
    if (file) {
        char line[128];
        while (fgets(line, sizeof(line), file)) {
            score_t entry = {0};
            /* A %31[^\r\n] sorvegeig olvassa a nevet (igy szokoz is lehet benne),
             * es max 31 karaktert enged, hogy ne tudjon tulcsordulni a puffer. */
            if (sscanf(line, "%d %31[^\r\n]", &entry.score, entry.name) != 2)
                continue;

            /* Beszuro rendezes kozvetlenul a top 10 tombbe: megkeressuk, hanyadik
             * helyre fer be a pontszam, a mogotte levoket eggyel hatrebb toljuk. */
            int index = 0;
            while (index < count && best[index].score >= entry.score)
                index++;
            if (index == TOP_SCORES)
                continue;
            if (count < TOP_SCORES)
                count++;
            for (int i = count - 1; i > index; i--)
                best[i] = best[i - 1];
            best[index] = entry;
        }
        fclose(file);
    }

    printf("%-5s %-31s %s\n", "Hely", "Jatekos", "Pont");
    for (int i = 0; i < count; i++)
        printf("%-5d %-31s %d\n", i + 1, best[i].name, best[i].score);
    if (count == 0)
        puts("Meg nincs eredmeny.");
}
