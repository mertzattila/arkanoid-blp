/// @file
/// @brief Linuxos Arkanoid-modul.

#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "../include/config.h"
#include "game.h"
#include "protocol.h"
#include "render.h"
#include "scoreboard.h"
#include "serial.h"

/// Kilepesi keres jelzese a fo ciklusnak.
static volatile sig_atomic_t quit;
/// A terminal atmeretezese utan uj rajzolas szukseges.
static volatile sig_atomic_t redraw;

/// @brief Leallitast ker a fo ciklustol.
/// @param signal_number A fogadott jelzes szama.
static void stop(int signal_number)
{
    (void)signal_number;
    quit = 1;
}

/// @brief Ujrarajzolast ker a terminal meretvaltozasakor.
/// @param signal_number A fogadott jelzes szama.
static void resize(int signal_number)
{
    (void)signal_number;
    redraw = 1;
}

/// @brief Kiolvassa a monoton orat.
/// @return Az ora allasa ezredmasodpercben.
static long long now_ms(void)
{
    struct timespec time;
    clock_gettime(CLOCK_MONOTONIC, &time);
    long long seconds = time.tv_sec;
    return seconds * 1000 + time.tv_nsec / 1000000;
}

/// @brief A billentyut a soros protokoll parancskodjara forditja.
/// @param key A terminalrol beolvasott karakter.
/// @return A parancskod, vagy nulla, ha nincs jatekparancs.
static char keyboard_command(char key)
{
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
        /// A menu puffereles nelkul olvas, mert a jatek kesobb read()-et hasznal.
        setvbuf(stdin, NULL, _IONBF, 0);
        if (config_menu(&cfg) < 0)
            return EXIT_SUCCESS;
    }

    struct sigaction action = {.sa_handler = stop};
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);
    action.sa_handler = resize;
    sigaction(SIGWINCH, &action, NULL);

    if (render_start() < 0) {
        fputs("A jatekot interaktiv terminalban inditsd.\n", stderr);
        return EXIT_FAILURE;
    }
    int serial = serial_open(cfg.device, cfg.baud);
    if (serial < 0) {
        perror(cfg.device);
        puts("Soros port nelkul folytatom.");
    }

    game_t game;
    game_init(&game, &cfg);
    render_draw(&game, &cfg);
    serial_send_state(serial, &game);

    /// A poll egyszerre figyeli a terminalt es a soros portot. A -1-es portot kihagyja.
    struct pollfd fds[] = {{STDIN_FILENO, POLLIN, 0}, {serial, POLLIN, 0}};
    long long next_step = now_ms() + cfg.speed_ms;
    int status = EXIT_SUCCESS;

    while (!quit) {
        if (redraw) {
            redraw = 0;
            render_draw(&game, &cfg);
        }
        /// Futo menetben legfeljebb a kovetkezo labdalepesig varunk.
        long long remaining = next_step - now_ms();
        int timeout = 250;
        if (game.state == RUNNING)
            timeout = remaining > 0 ? (int)remaining : 0;
        if (poll(fds, 2, timeout) < 0) {
            if (errno == EINTR)
                continue;
            perror("poll");
            status = EXIT_FAILURE;
            break;
        }

        bool changed = false;
        for (int i = 0; i < 2 && !quit; i++) {
            if (fds[i].revents & POLLIN) {
                /// Az olvashatosagi jelzes utan forrasonkent egyszer olvasunk.
                char input[32];
                ssize_t count = read(fds[i].fd, input, sizeof(input));
                if (i == 0 && count == 0)
                    quit = 1;
                for (ssize_t j = 0; j < count && !quit; j++) {
                    game_state_t before = game.state;
                    char command = i == 0 ? keyboard_command(input[j]) : input[j];
                    if (game_command(&game, &cfg, command))
                        changed = true;
                    /// Inditaskor es folytataskor innen indul az uj lepeskoz.
                    if (before != RUNNING && game.state == RUNNING)
                        next_step = now_ms() + cfg.speed_ms;
                }
            }

            if (fds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                if (i == 0) {
                    quit = 1;
                } else {
                    close(serial);
                    fds[i].fd = -1;
                    serial = -1;
                }
            }
        }
        if (quit)
            break;

        if (game.state == RUNNING && now_ms() >= next_step) {
            changed = game_step(&game, &cfg);
            next_step = now_ms() + cfg.speed_ms;
            /// Az eredmenyt a menetet befejezo lepes utan mentjuk.
            if ((game.state == WIN || game.state == GAME_OVER) &&
                scoreboard_add(cfg.player, game.score) < 0)
                fputs("Az eredmenyt nem sikerult menteni.\n", stderr);
        }

        if (changed) {
            render_draw(&game, &cfg);
            serial_send_state(serial, &game);
        }
    }

    render_stop();
    if (serial >= 0)
        close(serial);
    return status;
}
