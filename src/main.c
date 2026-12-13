/// @file
/// @brief Belepesi pont, jelzeskezeles es poll()-alapu esemenyhurok.

#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "config.h"
#include "game.h"
#include "protocol.h"
#include "render.h"
#include "scoreboard.h"
#include "serial.h"

/* Signal handlerbol csak volatile sig_atomic_t valtozot szabad piszkalni,
 * kulonben a fordito optimalizalhatna vagy megszakitas kozben serulhetne. */
/// Kilepesi keres jelzese a fo ciklusnak.
static volatile sig_atomic_t quit;
/// A terminal atmeretezese utan uj rajzolas szukseges.
static volatile sig_atomic_t redraw;

/// @brief Leallitast ker a fo ciklustol (SIGINT / SIGTERM).
/// @param signal_number A fogadott jelzes szama.
static void stop(int signal_number)
{
    (void)signal_number;
    quit = 1;
}

/// @brief Ujrarajzolast ker a terminal meretvaltozasakor (SIGWINCH).
/// @param signal_number A fogadott jelzes szama.
static void resize(int signal_number)
{
    (void)signal_number;
    redraw = 1;
}

/// @brief Kiolvassa a monoton orat (rendszerora-allitas nem zavarja meg).
/// @return Az ora allasa ezredmasodpercben.
static long long now_ms(void)
{
    struct timespec time;
    clock_gettime(CLOCK_MONOTONIC, &time);
    long long seconds = time.tv_sec;
    return seconds * 1000 + time.tv_nsec / 1000000;
}

/// @brief A terminalrol erkezo bajtot (nyilakkal egyutt) parancskodra forditja.
/// @param key A terminalrol beolvasott karakter.
/// @return A parancskod, vagy nulla, ha nincs jatekparancs.
static char keyboard_command(char key)
{
    /* A nyilbillentyuk 3 bajtos ANSI escape szekvenciat kuldenek (pl. balra: ESC [ D,
     * jobbra: ESC [ C). Ha ezeket nem szurnenk ki, a 'D' jobbra vinne a balra nyilnal,
     * a Delete/PgUp vegen levo '~' pedig kileptetne a programbol.
     *   esc_state == 0: normal karakter
     *   esc_state == 1: epp ESC ('\033') jott
     *   esc_state == 2: ESC [ vagy ESC O utan vagyunk, varjuk a zaro betut */
    static int esc_state = 0;

    if (esc_state == 1) {
        if (key == '[' || key == 'O') {
            esc_state = 2;
            return '\0';
        }
        /* Ha csak siman ESC-et nyomtak es utana egy rendes betut, kezeljuk normalisan. */
        esc_state = 0;
    } else if (esc_state == 2) {
        /* A parameter-bajtokat (pl. '1', ';', '5' egy Ctrl+nyilnal vagy PgUp-nal) atugorjuk. */
        if (key >= '0' && key <= '?')
            return '\0';
        esc_state = 0;
        if (key == 'D')
            return PROTO_MOVE_LEFT;
        if (key == 'C')
            return PROTO_MOVE_RIGHT;
        return '\0';
    }

    if (key == '\033') {
        esc_state = 1;
        return '\0';
    }

    switch (key) {
    case 'a': case 'A': return PROTO_MOVE_LEFT;
    case 'd': case 'D': return PROTO_MOVE_RIGHT;
    case ' ': return PROTO_LAUNCH;
    case 'p': case 'P': return PROTO_PAUSE;
    case 'q': case 'Q': case '~': quit = 1; break;
    }
    return '\0';
}

/// @brief Feldolgozza a beallitasokat es futtatja a jatek esemenyciklusat.
/// @param argc A parancssori argumentumok szama.
/// @param argv A parancssori argumentumok.
/// @return A program kilepesi allapota.
int main(int argc, char **argv)
{
    config_t cfg;
    int result = config_parse(&cfg, argc, argv);
    if (result != 0)
        return result < 0 ? EXIT_FAILURE : EXIT_SUCCESS;
    if (cfg.scores_only) {
        scoreboard_print();
        return EXIT_SUCCESS;
    }
    if (cfg.menu) {
        /* Kikapcsoljuk a stdio pufferelest az stdin-en, hogy a menu fgets()-e ne
         * nyeljen el elore karaktereket a kesobbi nyers read() elol. */
        setvbuf(stdin, NULL, _IONBF, 0);
        if (config_menu(&cfg) < 0)
            return EXIT_SUCCESS;
    }

    /* Tiszta kilepes Ctrl-C / kill eseten (hogy a render_stop() visszaallitsa a terminalt),
     * es automatikus ujrarajzolas ablakatmeretezeskor. */
    struct sigaction action = {.sa_handler = stop};
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);
    action.sa_handler = resize;
    sigaction(SIGWINCH, &action, NULL);

    /* A soros portot meg az alternativ kepernyo elott nyitjuk meg, hogy ha baj van
     * (pl. nincs bedugva a kartya vagy nincs dialout jog), a hibauzenet lathato legyen. */
    int serial = serial_open(cfg.device, cfg.baud);
    if (serial < 0)
        perror(cfg.device);

    if (render_start() < 0) {
        if (serial >= 0)
            close(serial);
        fputs("A jatekot interaktiv terminalban inditsd.\n", stderr);
        return EXIT_FAILURE;
    }

    game_t game;
    game_init(&game, &cfg);
    render_draw(&game, &cfg, serial >= 0);
    serial_send_state(serial, &game);

    /* Egyetlen szalban figyeljuk a billentyuzetet es a soros portot: ha a serial == -1
     * (nincs kartya), a poll() szabvany szerint automatikusan figyelmen kivul hagyja. */
    struct pollfd fds[] = {{STDIN_FILENO, POLLIN, 0}, {serial, POLLIN, 0}};
    long long next_step = now_ms() + cfg.speed_ms;
    int status = EXIT_SUCCESS;
    bool save_failed = false;

    while (!quit) {
        if (redraw) {
            redraw = 0;
            render_draw(&game, &cfg, serial >= 0);
        }

        /* Futo jateknal pont a kovetkezo labdalepesig alszunk a poll()-ban (nincs CPU-porgetes),
         * allas/szunet kozben pedig 250 ms-onkent felkelunk, hogy a quit/redraw biztosan lefusson. */
        long long remaining = next_step - now_ms();
        int timeout = 250;
        if (game.state == RUNNING)
            timeout = remaining > 0 ? (int)remaining : 0;
        if (poll(fds, 2, timeout) < 0) {
            /* Jelzes (pl. SIGWINCH vagy SIGINT) megszakitotta a poll()-t -> nem valodi hiba. */
            if (errno == EINTR)
                continue;
            perror("poll");
            status = EXIT_FAILURE;
            break;
        }

        bool changed = false;
        for (int i = 0; i < 2 && !quit; i++) {
            if (fds[i].revents & POLLIN) {
                /* Egyszerre max 32 bajtot olvasunk ki, ha tobb gombnyomas is osszegyult. */
                char input[32];
                ssize_t count = read(fds[i].fd, input, sizeof(input));
                if (i == 0 && count == 0)
                    quit = 1;
                for (ssize_t j = 0; j < count && !quit; j++) {
                    game_state_t before = game.state;
                    /* A billentyuzet karaktereit leforditjuk a kozos protokollra,
                     * a soros portrol mar eleve 'L'/'R' parancsok jonnek. */
                    char command = i == 0 ? keyboard_command(input[j]) : input[j];
                    if (game_command(&game, &cfg, command))
                        changed = true;
                    /* Inditaskor / szunetbol folytataskor innen ketyeg az uj lepeskoz. */
                    if (before != RUNNING && game.state == RUNNING)
                        next_step = now_ms() + cfg.speed_ms;
                }
            }

            /* Ha kozben lehuzzak az STK3700-at, lezarjuk a portot es megy tovabb billentyuzettel. */
            if (fds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                if (i == 0) {
                    quit = 1;
                } else {
                    close(serial);
                    fds[i].fd = -1;
                    serial = -1;
                    changed = true;
                }
            }
        }
        if (quit)
            break;

        if (game.state == RUNNING && now_ms() >= next_step) {
            if (game_step(&game, &cfg))
                changed = true;
            next_step = now_ms() + cfg.speed_ms;
            /* Az eredmenyt a menetet lezaro lepesnel mentjuk a fajlba. */
            if ((game.state == WIN || game.state == GAME_OVER) &&
                scoreboard_add(cfg.player, game.score) < 0)
                save_failed = true;
        }

        if (changed) {
            render_draw(&game, &cfg, serial >= 0);
            serial_send_state(serial, &game);
        }
    }

    render_stop();
    if (save_failed)
        fputs("Figyelem: az eredmenyt nem sikerult elmenteni a scoreboard.txt fajlba.\n", stderr);
    if (serial >= 0)
        close(serial);
    return status;
}
