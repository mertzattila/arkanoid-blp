#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syslog.h>

#include "scoreboard.h"

/* ---------------------------------------------------------------------------
 *  Az eredmenyek beolvasasa az allomanybol a megadott tombbe.
 *  Visszateresi ertek: a beolvasott sorok (eredmenyek) szama.
 * ------------------------------------------------------------------------- */
static size_t scoreboard_read(const char *path, score_entry_t *entries, size_t max) {
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        /* meg nincs eredmenytabla - ez nem hiba */
        return 0;
    }

    size_t n = 0;
    while (n < max) {
        unsigned score;
        char name[SCORE_NAME_MAX];

        /* soronkent: <pontszam> <nev>. A nev max SCORE_NAME_MAX-1 karakter. */
        int r = fscanf(f, "%u %31s", &score, name);
        if (r != 2) {
            break; /* fajl vege vagy formatumhiba */
        }

        entries[n].score = score;
        strncpy(entries[n].name, name, SCORE_NAME_MAX - 1);
        entries[n].name[SCORE_NAME_MAX - 1] = '\0';
        n++;
    }

    fclose(f);
    return n;
}

/* ---------------------------------------------------------------------------
 *  Osszehasonlito fuggveny a rendezeshez (csokkeno pontszam szerint)
 * ------------------------------------------------------------------------- */
static int score_cmp(const void *a, const void *b) {
    const score_entry_t *ea = a;
    const score_entry_t *eb = b;

    if (eb->score > ea->score) {
        return 1;
    }
    if (eb->score < ea->score) {
        return -1;
    }
    return 0;
}

/* ---------------------------------------------------------------------------
 *  Uj eredmeny hozzaadasa es az allomany ujrairasa (rendezve)
 * ------------------------------------------------------------------------- */
int scoreboard_add(const char *path, const char *name, unsigned score) {
    score_entry_t entries[SCORE_MAX_ROWS];

    /* meglevo eredmenyek beolvasasa */
    size_t n = scoreboard_read(path, entries, SCORE_MAX_ROWS);

    /* uj eredmeny hozzaadasa (ha van meg hely) */
    if (n < SCORE_MAX_ROWS) {
        entries[n].score = score;
        strncpy(entries[n].name, name, SCORE_NAME_MAX - 1);
        entries[n].name[SCORE_NAME_MAX - 1] = '\0';
        n++;
    }

    /* rendezes csokkeno pontszam szerint */
    qsort(entries, n, sizeof(score_entry_t), score_cmp);

    /* az egesz tabla visszairasa (a legjobb eredmenyek elol) */
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        syslog(LOG_ERR, "Nem sikerult megnyitni az eredmenytablat irasra: %s", path);
        return -1;
    }

    for (size_t i = 0; i < n; i++) {
        fprintf(f, "%u %s\n", entries[i].score, entries[i].name);
    }

    fclose(f);
    syslog(LOG_INFO, "Eredmeny mentve: %s %u pont", name, score);
    return 0;
}

/* ---------------------------------------------------------------------------
 *  Az eredmenytabla rendezett, keretezett kiirasa a stdout-ra
 *  (strukturalt adatmegjelenites)
 * ------------------------------------------------------------------------- */
void scoreboard_print(const char *path) {
    score_entry_t entries[SCORE_MAX_ROWS];
    size_t n = scoreboard_read(path, entries, SCORE_MAX_ROWS);

    qsort(entries, n, sizeof(score_entry_t), score_cmp);

    /* ANSI szinek: a fejlec sarga, a dobogos helyek kiemelve */
    printf("\n");
    printf("  \033[1;33m+------+--------------------------+----------+\033[0m\n");
    printf("  \033[1;33m| Hely | Jatekos                  | Pontszam |\033[0m\n");
    printf("  \033[1;33m+------+--------------------------+----------+\033[0m\n");

    if (n == 0) {
        printf("  |      | \033[2m(meg nincs eredmeny)\033[0m     |          |\n");
    }

    for (size_t i = 0; i < n; i++) {
        /* a dobogos helyek szinezese */
        const char *color = "";
        if (i == 0) {
            color = "\033[1;33m"; /* arany */
        } else if (i == 1) {
            color = "\033[1;37m"; /* ezust */
        } else if (i == 2) {
            color = "\033[0;33m"; /* bronz */
        }

        printf("  | %s%4zu\033[0m | %s%-24s\033[0m | %s%8u\033[0m |\n",
               color, i + 1, color, entries[i].name, color, entries[i].score);
    }

    printf("  \033[1;33m+------+--------------------------+----------+\033[0m\n\n");
}
