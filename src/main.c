#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syslog.h>
#include <time.h>
#include <unistd.h>

#include "config.h"
#include "game.h"
#include "render.h"
#include "scoreboard.h"
#include "serial.h"

/* ---------------------------------------------------------------------------
 *  Arkanoid - Linux oldali foprogram
 * ---------------------------------------------------------------------------
 *  A program felepitese a laborokon tanult beagyazott Linux alkalmazas-
 *  szerkezetet koveti:
 *    - konfiguracio (alapertelmezes -> config fajl -> parancssor)
 *    - naplozas a syslog alrendszeren keresztul
 *    - egyszalu esemenyhurok poll() rendszerhivassal (pszeudo-parhuzamos
 *      mukodes: egyszerre varunk a billentyuzetre, a soros portra es a
 *      jatekora idozitojere, versenyhelyzet nelkul)
 *    - jelzeskezeles a biztonsagos kilepeshez (terminal visszaallitasa)
 * ------------------------------------------------------------------------- */

/* kilepest jelzo globalis flag (a jelzeskezelo allitja be) */
static volatile sig_atomic_t g_quit = 0;

/* ---------------------------------------------------------------------------
 *  Jelzeskezelo: SIGINT / SIGTERM eseten tiszta kilepest kezdemenyezunk
 * ------------------------------------------------------------------------- */
static void sig_handler(int signo) {
    (void)signo;
    g_quit = 1;
}

/* ---------------------------------------------------------------------------
 *  Monoton ido lekerdezese ezredmasodpercben (a jatekora idozitesehez)
 * ------------------------------------------------------------------------- */
static long now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

int main(int argc, char *argv[]) {
    /* --- kapcsolodas a rendszernaplohoz --- */
    openlog("arkanoid", LOG_PID, LOG_USER);

    /* --- konfiguracio osszeallitasa (3 szint, novekvo precedencia) --- */
    config_t cfg;
    config_set_defaults(&cfg);

    /* elso korben csak a config fajl utvonalat (-f) kell ismernunk, ezert
     * eloszor a teljes parancssort feldolgozzuk az alapertelmezes folott,
     * majd betoltjuk a config fajlt, vegul MEGISMET a parancssort, hogy az
     * felulirja a config fajlbol jott ertekeket. Igy a parancssor mindig
     * nyer a konfiguracios fajl felett. */
    config_parse_args(&cfg, argc, argv);
    config_load_file(&cfg, cfg.config_path);
    optind = 1; /* a getopt ujrainditasa a masodik korhoz */
    config_parse_args(&cfg, argc, argv);

    /* naplozasi szint beallitasa */
    setlogmask(LOG_UPTO(cfg.loglevel));
    config_log(&cfg);

    /* --- -H kapcsolo: csak az eredmenytablat irjuk ki, majd kilepunk --- */
    if (cfg.show_scoreboard) {
        scoreboard_print(cfg.score_path);
        closelog();
        return EXIT_SUCCESS;
    }

    /* --- jelzeskezelok beallitasa --- */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sig_handler;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    /* --- soros port megnyitasa (ha nem csak-Linux modban vagyunk) --- */
    int sfd = -1;
    if (!cfg.no_serial) {
        sfd = serial_open(cfg.serial_dev, cfg.serial_speed);
        if (sfd == -1) {
            fprintf(stderr,
                    "Figyelem: a soros port (%s) nem nyithato meg, "
                    "csak Linux modban futok.\n"
                    "(Indithatod -N kapcsoloval is a soros port nelkul.)\n",
                    cfg.serial_dev);
            syslog(LOG_WARNING, "Soros port nelkul folytatom (csak Linux mod).");
        }
    }

    /* --- jatek inicializalasa --- */
    game_t game;
    game_init(&game, &cfg);

    /* --- terminal elokeszitese (nyers mod, kepernyo) --- */
    render_init();
    render_draw(&game);
    serial_send_state(sfd, &game);

    /* --- poll() esemenyforrasok osszeallitasa --- */
    /* fds[0]: billentyuzet (stdin), fds[1]: soros port (ha van) */
    struct pollfd fds[2];
    nfds_t nfds = 1;
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;
    if (sfd >= 0) {
        fds[1].fd = sfd;
        fds[1].events = POLLIN;
        nfds = 2;
    }

    /* a jatekora kovetese: mikor volt az utolso jateklepes */
    long last_tick = now_ms();

    /* ======================= fo esemenyhurok ========================= */
    while (!g_quit) {
        /* a poll() idokorlatja annyi, amennyi a kovetkezo jateklepesig van */
        long elapsed = now_ms() - last_tick;
        int timeout = (int)((long)cfg.speed_ms - elapsed);
        if (timeout < 0) {
            timeout = 0;
        }

        int ret = poll(fds, nfds, timeout);

        if (ret == -1) {
            if (g_quit) {
                break; /* jelzes szakitotta meg a poll()-t */
            }
            continue;
        }

        /* --- billentyuzet esemeny (stdin) --- */
        if (fds[0].revents & (POLLIN | POLLHUP)) {
            char c;
            ssize_t rd;

            /* EOF a standard bemeneten (pl. lezart pipe): kilepes */
            if (fds[0].revents & POLLHUP) {
                g_quit = 1;
            }

            while ((rd = read(STDIN_FILENO, &c, 1)) == 1) {
                switch (c) {
                case 'a':
                case 'A':
                    game_move_left(&game);
                    break;
                case 'd':
                case 'D':
                    game_move_right(&game);
                    break;
                case ' ':
                    if (game.state == GS_WIN || game.state == GS_GAMEOVER) {
                        /* uj jatek inditasa a vege utan */
                        game_init(&game, &cfg);
                    } else {
                        game_launch(&game);
                    }
                    break;
                case 'p':
                case 'P':
                    game_toggle_pause(&game);
                    break;
                case 'q':
                case 'Q':
                case '~':
                    g_quit = 1;
                    break;
                default:
                    break;
                }
                if (g_quit) {
                    break;
                }
            }

            /* read() == 0: a standard bemenet lezarodott (EOF) */
            if (rd == 0) {
                g_quit = 1;
            }
        }

        /* --- soros port esemeny (a kartyarol erkezo parancsok) --- */
        if (nfds == 2 && (fds[1].revents & POLLIN)) {
            serial_handle_input(sfd, &game);
        }

        /* --- jatekora: jateklepes, ha letelt az ido --- */
        if (now_ms() - last_tick >= (long)cfg.speed_ms) {
            game_tick(&game, &cfg);
            last_tick = now_ms();
        }

        /* --- ujrarajzolas es a kartya frissitese, ha valtozott az allapot --- */
        if (game.dirty) {
            render_draw(&game);
            serial_send_state(sfd, &game);
            game.dirty = false;

            /* jatek vege: eredmeny mentese a scoreboardba (egyszer) */
            static bool saved = false;
            if ((game.state == GS_WIN || game.state == GS_GAMEOVER) && !saved) {
                scoreboard_add(cfg.score_path, cfg.player, game.score);
                saved = true;
            } else if (game.state == GS_READY && game.score == 0) {
                saved = false; /* uj jatek kezdodott, engedjuk ujra menteni */
            }
        }
    }

    /* ======================= kilepes / takaritas ===================== */
    render_restore();

    if (sfd >= 0) {
        close(sfd);
    }

    /* az eredmenytabla kiirasa a terminalra kilepeskor */
    printf("Koszonjuk a jatekot, %s!\n", cfg.player);
    scoreboard_print(cfg.score_path);

    syslog(LOG_INFO, "Arkanoid leall. Vegso pontszam: %u", game.score);
    closelog();

    return EXIT_SUCCESS;
}
