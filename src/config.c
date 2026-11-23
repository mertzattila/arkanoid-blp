#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/syslog.h>

#include "config.h"

/* ---------------------------------------------------------------------------
 *  Alapertelmezett ertekek betoltese
 * ------------------------------------------------------------------------- */
void config_set_defaults(config_t *cfg) {
    memset(cfg, 0, sizeof(*cfg));

    strncpy(cfg->serial_dev, DEFAULT_SERIAL_DEV, PATH_MAX - 1);
    cfg->serial_speed = DEFAULT_SERIAL_SPEED;
    cfg->no_serial = false;

    cfg->speed_ms = DEFAULT_SPEED_MS;
    cfg->brick_rows = DEFAULT_BRICK_ROWS;
    cfg->brick_cols = DEFAULT_BRICK_COLS;
    cfg->lives = DEFAULT_LIVES;

    /* a jatekos neve: a kornyezeti valtozobol, ha van, egyebkent <player> */
    const char *envname = getenv("ARKANOID_PLAYER");
    if (envname != NULL) {
        strncpy(cfg->player, envname, NAME_MAX);
    } else {
        strcpy(cfg->player, "player");
    }

    cfg->loglevel = DEFAULT_LOGLEVEL;
    strncpy(cfg->config_path, DEFAULT_CONFIG_PATH, PATH_MAX - 1);
    strncpy(cfg->score_path, DEFAULT_SCORE_PATH, PATH_MAX - 1);
}

/* ---------------------------------------------------------------------------
 *  Egy kulcs=ertek sor alkalmazasa a konfiguraciora
 * ------------------------------------------------------------------------- */
static void config_apply_kv(config_t *cfg, const char *key, const char *val) {
    if (strcasecmp(key, "serial_dev") == 0) {
        strncpy(cfg->serial_dev, val, PATH_MAX - 1);
    } else if (strcasecmp(key, "serial_speed") == 0) {
        cfg->serial_speed = strtoul(val, NULL, 10);
    } else if (strcasecmp(key, "speed_ms") == 0) {
        cfg->speed_ms = strtoul(val, NULL, 10);
    } else if (strcasecmp(key, "brick_rows") == 0) {
        cfg->brick_rows = strtoul(val, NULL, 10);
    } else if (strcasecmp(key, "brick_cols") == 0) {
        cfg->brick_cols = strtoul(val, NULL, 10);
    } else if (strcasecmp(key, "lives") == 0) {
        cfg->lives = strtoul(val, NULL, 10);
    } else if (strcasecmp(key, "player") == 0) {
        strncpy(cfg->player, val, NAME_MAX);
    } else if (strcasecmp(key, "score_path") == 0) {
        strncpy(cfg->score_path, val, PATH_MAX - 1);
    } else {
        syslog(LOG_WARNING, "Ismeretlen konfiguracios kulcs: '%s'", key);
    }
}

/* ---------------------------------------------------------------------------
 *  Konfiguracios allomany betoltese (kulcs=ertek sorok, '#' a komment)
 * ------------------------------------------------------------------------- */
void config_load_file(config_t *cfg, const char *path) {
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        /* nincs config fajl - nem hiba, marad az alapertelmezes */
        syslog(LOG_DEBUG, "Nincs konfiguracios allomany (%s), alapertelmezes.", path);
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), f) != NULL) {
        /* sorvege es korulvevo whitespace levagasa */
        char *p = line;
        while (*p == ' ' || *p == '\t') {
            p++;
        }

        /* ures sor vagy komment atugrasa */
        if (*p == '\0' || *p == '\n' || *p == '#') {
            continue;
        }

        /* kulcs=ertek szetvalasztasa az elso '=' menten */
        char *eq = strchr(p, '=');
        if (eq == NULL) {
            continue;
        }
        *eq = '\0';
        char *key = p;
        char *val = eq + 1;

        /* ertek vegerol a sorvege es az esetleges soron beluli komment
         * ('#' utani resz) levagasa */
        char *end = strpbrk(val, "#\r\n");
        if (end != NULL) {
            *end = '\0';
        }

        /* az ertek koruli whitespace levagasa (eleje) */
        while (*val == ' ' || *val == '\t') {
            val++;
        }
        /* es a vege */
        size_t vlen = strlen(val);
        while (vlen > 0 && (val[vlen - 1] == ' ' || val[vlen - 1] == '\t')) {
            val[--vlen] = '\0';
        }

        /* a kulcs vegerol is a whitespace levagasa */
        size_t klen = strlen(key);
        while (klen > 0 && (key[klen - 1] == ' ' || key[klen - 1] == '\t')) {
            key[--klen] = '\0';
        }

        config_apply_kv(cfg, key, val);
    }

    fclose(f);
    syslog(LOG_INFO, "Konfiguracio betoltve: %s", path);
}

/* ---------------------------------------------------------------------------
 *  Hasznalati utmutato (help, -h)
 * ------------------------------------------------------------------------- */
void config_print_usage(const char *progname) {
    printf("Arkanoid jatek (Linux oldal) - STK3700 vezerlessel\n\n");
    printf("Hasznalat: %s [kapcsolok]\n\n", progname);
    printf("Kapcsolok:\n");
    printf("  -d, --serial <dev=ESZK,speed=BPS>  soros port alopcioi\n");
    printf("  -d <eszkoz>                        soros porti eszkoz (pl. /dev/ttyACM0)\n");
    printf("  -s <bps>                           soros port sebessege (pl. 115200)\n");
    printf("  -v <ms>                            jatek sebessege (egy lepes ms-ben)\n");
    printf("  -r <szam>                          kiutheto teglasorok szama\n");
    printf("  -c <szam>                          teglak oszlopainak szama\n");
    printf("  -L <szam>                          kezdeti eletek szama\n");
    printf("  -u <nev>                           jatekos neve (scoreboardhoz)\n");
    printf("  -f <fajl>                          konfiguracios allomany utvonala\n");
    printf("  -l <szint>                         naplozasi szint (0..7)\n");
    printf("  -N                                 csak Linux mod (nincs soros port)\n");
    printf("  -H                                 eredmenytabla kiirasa es kilepes\n");
    printf("  -h, --help                         ezen sugo kiirasa\n\n");
    printf("Kornyezeti valtozok:\n");
    printf("  ARKANOID_PLAYER   a jatekos alapertelmezett neve\n\n");
    printf("Iranyitas (jatek kozben, Linux oldalrol):\n");
    printf("  a / d  vagy  balra / jobbra nyil   ut mozgatasa\n");
    printf("  szokoz                             labda / jatek inditasa\n");
    printf("  p                                  szunet\n");
    printf("  q  vagy  ~                         kilepes\n");
}

/* ---------------------------------------------------------------------------
 *  Parancssori kapcsolok feldolgozasa
 *  (getopt_long + getsubopt, a lab02 mintaja szerint)
 * ------------------------------------------------------------------------- */
void config_parse_args(config_t *cfg, int argc, char *argv[]) {
    int opt;

    /* hosszu parameterek */
    struct option longopts[] = {
        {"serial", required_argument, NULL, 'd'},
        {"help", no_argument, NULL, 'h'},
        {NULL, 0, NULL, 0}};

    /* a -d alopcioinak kulcs-indexei */
    enum {
        SO_DEV = 0,
        SO_SPEED
    };

    /* a -d alopcioinak kulcsai: "-d dev=/dev/ttyACM0,speed=115200" */
    char *subopts[] = {
        [SO_DEV] = "dev",
        [SO_SPEED] = "speed",
        NULL};

    while ((opt = getopt_long(argc, argv, "d:s:v:r:c:L:u:f:l:NHh", longopts, NULL)) != -1) {
        switch (opt) {
        case 'd': {
            /* a -d lehet egyszeru eszkoznev VAGY dev=..,speed=.. alopciok.
             * ha tartalmaz '=' jelet, alopcioknak ertelmezzuk. */
            if (strchr(optarg, '=') != NULL) {
                char *args = optarg;
                char *subval;
                bool errsubopts = false;
                while ((args[0] != '\0') && !errsubopts) {
                    switch (getsubopt(&args, subopts, &subval)) {
                    case SO_DEV:
                        strncpy(cfg->serial_dev, subval, PATH_MAX - 1);
                        break;
                    case SO_SPEED:
                        cfg->serial_speed = strtoul(subval, NULL, 10);
                        break;
                    default:
                        fprintf(stderr, "Hiba a -d alopcioinak feldolgozasakor!\n");
                        errsubopts = true;
                        break;
                    }
                }
            } else {
                strncpy(cfg->serial_dev, optarg, PATH_MAX - 1);
            }
        } break;
        case 's':
            cfg->serial_speed = strtoul(optarg, NULL, 10);
            break;
        case 'v':
            cfg->speed_ms = strtoul(optarg, NULL, 10);
            break;
        case 'r':
            cfg->brick_rows = strtoul(optarg, NULL, 10);
            break;
        case 'c':
            cfg->brick_cols = strtoul(optarg, NULL, 10);
            break;
        case 'L':
            cfg->lives = strtoul(optarg, NULL, 10);
            break;
        case 'u':
            strncpy(cfg->player, optarg, NAME_MAX);
            break;
        case 'f':
            strncpy(cfg->config_path, optarg, PATH_MAX - 1);
            break;
        case 'l':
            cfg->loglevel = strtoul(optarg, NULL, 10);
            break;
        case 'N':
            cfg->no_serial = true;
            break;
        case 'H':
            /* csak az eredmenytablat irjuk ki, a jatek nem indul el.
             * a tenyleges kiirast a main() vegzi, miutan a config_path
             * alapjan betoltotte az esetleges config fajlt is. */
            cfg->show_scoreboard = true;
            break;
        case 'h':
            config_print_usage(argv[0]);
            exit(EXIT_SUCCESS);
        case '?':
        default:
            fprintf(stderr, "Ismeretlen vagy hianyos kapcsolo!\n");
            config_print_usage(argv[0]);
            exit(EXIT_FAILURE);
        }
    }

    /* a tegla-meretek korlatozasa a palya altal megengedett maximumra */
    if (cfg->brick_rows > MAX_BRICK_ROWS) {
        cfg->brick_rows = MAX_BRICK_ROWS;
    }
    if (cfg->brick_cols > MAX_BRICK_COLS) {
        cfg->brick_cols = MAX_BRICK_COLS;
    }
    if (cfg->brick_rows == 0) {
        cfg->brick_rows = 1;
    }
    if (cfg->brick_cols == 0) {
        cfg->brick_cols = 1;
    }
    if (cfg->speed_ms < 20) {
        cfg->speed_ms = 20; /* tul gyors jatek elkerulese */
    }
    if (cfg->lives == 0) {
        cfg->lives = 1;
    }
}

/* ---------------------------------------------------------------------------
 *  A konfiguracio naplozasa
 * ------------------------------------------------------------------------- */
void config_log(const config_t *cfg) {
    syslog(LOG_DEBUG,
           "Konfiguracio: player=%s serial=%s@%u no_serial=%d speed_ms=%u "
           "rows=%u cols=%u lives=%u score=%s",
           cfg->player, cfg->serial_dev, cfg->serial_speed, cfg->no_serial,
           cfg->speed_ms, cfg->brick_rows, cfg->brick_cols, cfg->lives,
           cfg->score_path);
}
