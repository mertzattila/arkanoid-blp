/// @file
/// @brief Linuxos Arkanoid-modul.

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

/// @brief Kiirja a parancssori sugot.
static void help(const char *program)
{
    printf("Hasznalat: %s [kapcsolok]\n"
           "  -m        Beallitasok a terminalos menuben\n"
           "  -r sor    Teglasorok (1-10)\n"
           "  -u nev    Jatekos neve (legfeljebb 31 bajt)\n"
           "  -H        Eredmenytabla\n"
           "  -h        Sugo\n"
           "Jatek: a/d mozgas, szokoz inditas, p szunet, q kilepes.\n",
           program);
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

    int option;
    while ((option = getopt(argc, argv, "r:u:mHh")) != -1) {
        switch (option) {
        case 'r': cfg->rows = number(optarg, 1, MAX_BRICK_ROWS); break;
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
        if (cfg->rows < 0) {
            fprintf(stderr, "Hibas ertek a -%c kapcsolonal. Lasd: -h\n", option);
            return -1;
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
        if (!newline && !feof(stdin)) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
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

/// @brief A terminalmenuben modositja a jatek beallitasait.
int config_menu(config_t *cfg)
{
    puts("ARKANOID - Jatekbeallitasok");
    puts("Enter: a szogletes zarojelben levo ertek marad.");
    if (ask("Teglasorok", &cfg->rows, 1, MAX_BRICK_ROWS) < 0 ||
        ask("Kezdo eletek", &cfg->lives, 1, 9) < 0)
        return -1;

    char input[64];
    for (;;) {
        printf("Jatekos neve [%s]: ", cfg->player);
        fflush(stdout);
        if (!fgets(input, sizeof(input), stdin))
            return -1;
        char *newline = strchr(input, '\n');
        if (newline) {
            *newline = '\0';
        } else if (!feof(stdin)) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
            puts("Tul hosszu jatekosnev.");
            continue;
        }
        if (input[0] == '\0')
            return 0;
        if (valid_name(input)) {
            strcpy(cfg->player, input);
            return 0;
        }
        puts("Hibas jatekosnev, probald ujra.");
    }
}
