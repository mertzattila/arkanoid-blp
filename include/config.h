#ifndef ARKANOID_CONFIG_H
#define ARKANOID_CONFIG_H

#include <limits.h>
#include <stdbool.h>

/* ===========================================================================
 *  Arkanoid - konfiguracio
 * ---------------------------------------------------------------------------
 *  A jatek parametereit harom helyrol lehet beallitani, novekvo
 *  precedenciaval (a kesobbi felulirja a korabbit):
 *    1. beepitett alapertelmezett ertekek  (legalacsonyabb)
 *    2. konfiguracios allomany (kulcs=ertek sorok)
 *    3. parancssori kapcsolok               (legmagasabb)
 *
 *  A kovetelmenyek szerint konfigurálhatónak kell lennie legalább a
 *  jatek sebessegenek, a kiutheto sorok szamanak es tovabbi
 *  parametereknek.
 * ===========================================================================
 */

/* a jatekter merete karakterekben (a pálya belső szélessége/magassága) */
#define BOARD_WIDTH   40
#define BOARD_HEIGHT  24

/* a teglasorok es -oszlopok felso korlatai (a jatekter merete szabja meg) */
#define MAX_BRICK_ROWS  10
#define MAX_BRICK_COLS  (BOARD_WIDTH / 4)

/* alapertelmezett ertekek */
#define DEFAULT_SERIAL_DEV   "/dev/ttyACM0"
#define DEFAULT_SERIAL_SPEED 115200
#define DEFAULT_SPEED_MS     120   /* egy jateklepes ideje ezredmasodpercben */
#define DEFAULT_BRICK_ROWS   5     /* kiutheto teglasorok szama              */
#define DEFAULT_BRICK_COLS   8     /* teglak oszlopainak szama               */
#define DEFAULT_LIVES        3     /* kezdeti eletek szama                   */
#define DEFAULT_LOGLEVEL     6     /* LOG_INFO (lasd syslog.h)               */
#define DEFAULT_CONFIG_PATH  "arkanoid.conf"
#define DEFAULT_SCORE_PATH   "scoreboard.txt"

/*
 *  A teljes futasi konfiguracio egy helyen. Gyakorlatilag minden
 *  programresznek szuksege van ra, ezert egy peldanyt hozunk belole letre
 *  es referencia szerint adjuk at.
 */
typedef struct {
    /* soros port */
    char serial_dev[PATH_MAX]; /* soros porti eszkoz (pl. /dev/ttyACM0) */
    unsigned serial_speed;     /* soros port sebessege bps-ben          */
    bool no_serial;            /* true: csak Linux, nincs kartya        */

    /* jatek parameterek */
    unsigned speed_ms;   /* egy jateklepes ideje ms-ben (kisebb = gyorsabb) */
    unsigned brick_rows; /* kiutheto teglasorok szama                       */
    unsigned brick_cols; /* teglak oszlopainak szama                        */
    unsigned lives;      /* kezdeti eletek szama                            */

    /* jatekos neve (a scoreboardhoz), kornyezeti valtozobol vagy -u       */
    char player[NAME_MAX + 1];

    /* egyeb */
    bool show_scoreboard;          /* -H: csak a tablat irja ki, majd kilep */
    unsigned loglevel;             /* naplozasi szint (0..7)               */
    char config_path[PATH_MAX];    /* konfiguracios allomany utvonala      */
    char score_path[PATH_MAX];     /* eredmenytabla allomany utvonala      */
} config_t;

/* alapertelmezett ertekekkel feltolti a konfiguracios strukturat */
void config_set_defaults(config_t *cfg);

/* betolti a konfiguraciot egy kulcs=ertek formatumu allomanybol.
 * ha a fajl nem letezik, csendben visszater (az alapertelmezes marad). */
void config_load_file(config_t *cfg, const char *path);

/* feldolgozza a parancssori kapcsolokat (ez irja felul mindent).
 * sikertelen feldolgozas eseten a program kilep. */
void config_parse_args(config_t *cfg, int argc, char *argv[]);

/* kiirja a hasznalati utmutatot (helpet) a megadott folyamra */
void config_print_usage(const char *progname);

/* a betarolt konfiguraciot naplozza (debug szinten) */
void config_log(const config_t *cfg);

#endif /* ARKANOID_CONFIG_H */
