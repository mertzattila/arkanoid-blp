/// @file
/// @brief Parancssori kapcsolok (getopt) es interaktiv terminalos menu.

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "config.h"

/// @brief Ellenorzi es szamma alakitja a szoveget.
static int number(const char *text, int min, int max)
{
    char *end;
    errno = 0;
    /* strtol jobb mint az atoi, mert itt latjuk, ha nem szam volt (end == text),
     * maradt mogotte szemet (*end != '\0'), vagy tulcsordult (errno != 0). */
    long value = strtol(text, &end, 10);
    if (errno || end == text || *end != '\0' || value < min || value > max)
        return -1;
    return (int)value;
}

/// @brief Ellenorzi a jatekosnev hosszat es tartalmat.
static bool valid_name(const char *name)
{
    return strlen(name) < PLAYER_SIZE && name[strspn(name, " \t")] != '\0' &&
           !strpbrk(name, "\r\n");
}

/// @brief Ellenorzi a soros eszkoz utvonalanak hosszat es tartalmat.
static bool valid_device(const char *device)
{
    return device[0] != '\0' && strlen(device) < DEVICE_SIZE &&
           !strpbrk(device, " \t\r\n");
}

/// @brief Kiirja a parancssori sugot.
static void help(const char *program)
{
    printf("Hasznalat: %s [kapcsolok]\n"
           "  -m          Beallitasok a terminalos menuben\n"
           "  -r sor      Teglasorok (1-%d)\n"
           "  -s ms       Labdalepes idokoze ms-ben (%d-%d, kisebb = gyorsabb)\n"
           "  -d eszkoz   Soros port eszkoz (alapertelmezett: /dev/ttyACM0)\n"
           "  -b baud     Soros port sebessege (%d-%d, alapertelmezett: 115200)\n"
           "  -u nev      Jatekos neve (legfeljebb %d bajt)\n"
           "  -H          Eredmenytabla\n"
           "  -h          Sugo\n"
           "Jatek: a/d vagy nyilak mozgas, szokoz inditas, p szunet, q kilepes.\n",
           program, MAX_BRICK_ROWS, MIN_SPEED_MS, MAX_SPEED_MS,
           MIN_BAUD, MAX_BAUD, PLAYER_SIZE - 1);
}

/// @brief Beallitja az alapertekeket es feldolgozza az inditasi kapcsolokat.
int config_parse(config_t *cfg, int argc, char **argv)
{
    *cfg = (config_t){
        .device = "/dev/ttyACM0", .baud = 115200, .speed_ms = 120,
        .rows = 5, .lives = 3, .player = "player"
    };
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        help(argv[0]);
        return 1;
    }

    /* A kettospont azt jelenti a getopt-nak, hogy az adott kapcsolo erteket var (optarg). */
    int option;
    while ((option = getopt(argc, argv, "r:s:d:b:u:mHh")) != -1) {
        switch (option) {
        case 'r':
            cfg->rows = number(optarg, 1, MAX_BRICK_ROWS);
            if (cfg->rows < 0) {
                fprintf(stderr, "Hibas ertek a -r kapcsolonal (1-%d). Lasd: -h\n",
                        MAX_BRICK_ROWS);
                return -1;
            }
            break;
        case 's':
            cfg->speed_ms = number(optarg, MIN_SPEED_MS, MAX_SPEED_MS);
            if (cfg->speed_ms < 0) {
                fprintf(stderr, "Hibas ertek a -s kapcsolonal (%d-%d). Lasd: -h\n",
                        MIN_SPEED_MS, MAX_SPEED_MS);
                return -1;
            }
            break;
        case 'd':
            if (!valid_device(optarg)) {
                fprintf(stderr, "Hibas soros eszkoznev.\n");
                return -1;
            }
            strcpy(cfg->device, optarg);
            break;
        case 'b':
            cfg->baud = number(optarg, MIN_BAUD, MAX_BAUD);
            if (cfg->baud < 0) {
                fprintf(stderr, "Hibas ertek a -b kapcsolonal (%d-%d). Lasd: -h\n",
                        MIN_BAUD, MAX_BAUD);
                return -1;
            }
            break;
        case 'm': cfg->menu = true; break;
        case 'H': cfg->scores_only = true; break;
        case 'u':
            if (!valid_name(optarg)) {
                fprintf(stderr, "Hibas jatekosnev.\n");
                return -1;
            }
            strcpy(cfg->player, optarg);
            break;
        case 'h': help(argv[0]); return 1;
        default: return -1;
        }
    }
    if (optind < argc) {
        fprintf(stderr, "Ismeretlen argumentum: %s\n", argv[optind]);
        return -1;
    }
    return 0;
}

/// @brief Beker egy egesz szamot a megadott tartomanybol.
static int ask(const char *label, int *value, int min, int max)
{
    char input[64];
    for (;;) {
        printf("%s (%d-%d) [%d]: ", label, min, max, *value);
        fflush(stdout);
        if (!fgets(input, sizeof(input), stdin))
            return -1;
        char *newline = strchr(input, '\n');
        /* Ha nem fert bele a sor a pufferbe, kitakaritjuk a maradekot sorvegeig,
         * kulonben a kovetkezo kerdesnel olvasna be a maradek karaktereket. */
        if (!newline) {
            int c = getchar();
            while (c != '\n' && c != EOF) {
                c = getchar();
            }
            puts("Tul hosszu ertek.");
            continue;
        }
        if (newline)
            *newline = '\0';
        if (input[0] == '\0')
            return 0;
        int n = number(input, min, max);
        if (n >= 0) {
            *value = n;
            return 0;
        }
        puts("Hibas ertek, probald ujra.");
    }
}

/// @brief Beker egy szoveges beallitast a megadott ellenorzovel.
static int ask_text(const char *label, char *dest, size_t size,
                    bool (*valid)(const char *))
{
    char input[256];
    for (;;) {
        printf("%s [%s]: ", label, dest);
        fflush(stdout);
        if (!fgets(input, sizeof(input), stdin))
            return -1;
        char *newline = strchr(input, '\n');
        if (newline) {
            *newline = '\0';
        } else if (!feof(stdin)) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
            puts("Tul hosszu ertek.");
            continue;
        }
        if (input[0] == '\0')
            return 0;
        if (strlen(input) < size && valid(input)) {
            strcpy(dest, input);
            return 0;
        }
        puts("Hibas ertek, probald ujra.");
    }
}

/// @brief A terminalmenuben modositja a jatek beallitasait.
int config_menu(config_t *cfg)
{
    puts("ARKANOID - Jatekbeallitasok");
    puts("Enter: a szogletes zarojelben levo ertek marad.");
    if (ask("Teglasorok", &cfg->rows, 1, MAX_BRICK_ROWS) < 0 ||
        ask("Sebesseg (ms, kisebb = gyorsabb)", &cfg->speed_ms,
            MIN_SPEED_MS, MAX_SPEED_MS) < 0 ||
        ask("Kezdo eletek", &cfg->lives, 1, 9) < 0 ||
        ask_text("Soros port", cfg->device, sizeof(cfg->device),
                 valid_device) < 0 ||
        ask_text("Jatekos neve", cfg->player, sizeof(cfg->player),
                 valid_name) < 0)
        return -1;
    return 0;
}
