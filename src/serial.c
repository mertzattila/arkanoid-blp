#include <asm/termbits.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syslog.h>
#include <unistd.h>

#include "protocol.h"
#include "serial.h"

/* ---------------------------------------------------------------------------
 *  Soros port megnyitasa es beallitasa (termios2 + ioctl, lab03 szerint)
 * ------------------------------------------------------------------------- */
int serial_open(const char *dev, unsigned speed) {
    /* nem blokkolo megnyitas: a poll() fogja kezelni az esemenyeket */
    int fd = open(dev, O_RDWR | O_NONBLOCK | O_NOCTTY);
    if (fd == -1) {
        syslog(LOG_ERR, "Nem sikerult megnyitni a soros portot: %s", dev);
        perror(dev);
        return -1;
    }

    /* jelenlegi beallitasok kiolvasasa */
    struct termios2 tio;
    if (ioctl(fd, TCGETS2, &tio) == -1) {
        perror(dev);
        close(fd);
        return -1;
    }

    /* 8 adatbit, nincs paritas, 1 stopbit (8N1), vetel engedelyezve,
     * nincs modemvezerlo-jel figyeles (CLOCAL) */
    tio.c_cflag &= ~CBAUD;
    tio.c_cflag |= BOTHER; /* tetszoleges (nem szabvanyos) sebesseg is */
    tio.c_cflag &= ~CSIZE;
    tio.c_cflag |= CS8 | CREAD | CLOCAL;
    tio.c_cflag &= ~PARENB;
    tio.c_cflag &= ~CSTOPB;

    /* nyers be- es kimeneti mod (nincs sorfeldolgozas, echo, stb.) */
    tio.c_iflag &= ~(IXON | IXOFF | IXANY | ICRNL | INLCR);
    tio.c_oflag &= ~OPOST;
    tio.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);

    /* azonnali olvasas, ne varjon egesz keretre */
    tio.c_cc[VMIN] = 0;
    tio.c_cc[VTIME] = 0;

    /* be- es kimeneti sebesseg beallitasa */
    tio.c_ispeed = speed;
    tio.c_ospeed = speed;

    if (ioctl(fd, TCSETS2, &tio) == -1) {
        perror(dev);
        close(fd);
        return -1;
    }

    syslog(LOG_INFO, "Soros port megnyitva: %s @ %u bps", dev, speed);
    return fd;
}

/* ---------------------------------------------------------------------------
 *  Jatekallas kuldese a kartyanak (a protokoll szerint)
 * ------------------------------------------------------------------------- */
void serial_send_state(int fd, const game_t *g) {
    if (fd < 0) {
        return; /* csak Linux mod: nincs mit kuldeni */
    }

    char buf[64];
    int len;

    /* allapot-betu kivalasztasa */
    char st = PROTO_STATE_RUNNING;
    switch (g->state) {
    case GS_PAUSED:   st = PROTO_STATE_PAUSED; break;
    case GS_WIN:      st = PROTO_STATE_WIN; break;
    case GS_GAMEOVER: st = PROTO_STATE_GAMEOVER; break;
    default:          st = PROTO_STATE_RUNNING; break;
    }

    /* az osszes allapotsor egyben: a kartya '\n' mentén darabol */
    len = snprintf(buf, sizeof(buf), "%c%u\n%c%u\n%c%u\n%c%c\n",
                   PROTO_SCORE, g->score,
                   PROTO_LIVES, g->lives,
                   PROTO_LEVEL, g->level,
                   PROTO_STATE, st);

    if (len > 0) {
        ssize_t w = write(fd, buf, (size_t)len);
        if (w == -1) {
            syslog(LOG_WARNING, "Soros iras sikertelen (kartya lecsatlakozott?)");
        }
    }
}

/* ---------------------------------------------------------------------------
 *  A kartyarol erkezo vezerlo parancsok feldolgozasa
 * ------------------------------------------------------------------------- */
void serial_handle_input(int fd, game_t *g) {
    if (fd < 0) {
        return;
    }

    char buf[32];
    ssize_t n = read(fd, buf, sizeof(buf));
    if (n <= 0) {
        return;
    }

    /* minden beerkezett byte egy-egy vezerlo parancs (lasd protocol.h) */
    for (ssize_t i = 0; i < n; i++) {
        switch (buf[i]) {
        case PROTO_MOVE_LEFT:
            game_move_left(g);
            break;
        case PROTO_MOVE_RIGHT:
            game_move_right(g);
            break;
        case PROTO_LAUNCH:
            game_launch(g);
            break;
        case PROTO_PAUSE:
            game_toggle_pause(g);
            break;
        default:
            /* ismeretlen byte (pl. zaj) - figyelmen kivul hagyjuk */
            break;
        }
    }
}
