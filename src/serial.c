/// @file
/// @brief Linux oldali soros port kezeles (termios2) es STK3700 allapotkuldes.

#include <asm/termbits.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "protocol.h"
#include "serial.h"

/// @brief Megnyitja es nyers 8N1 modba allitja a soros eszkozt (termios2).
int serial_open(const char *device, int baud)
{
    /* O_NOCTTY: ne legyen a soros port a folyamat vezerlo terminalja.
     * O_NONBLOCK: a megnyitas es a read/write se akassza meg a fo ciklust. */
    int fd = open(device, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0)
        return -1;

    /* Eloszor kiolvassuk a port aktualis beallitasait (TCGETS2), hogy ne
     * nullazzunk le semmi driver-specifikus mezot, csak amire szukseg van. */
    struct termios2 port;
    if (ioctl(fd, TCGETS2, &port) < 0) {
        int error = errno;
        close(fd);
        errno = error;
        return -1;
    }

    /* Nyers mod: ne nyuljon bele a kernel a bajtokba (nincs echo, nincs
     * sorpuffereles, nincs CR/LF atalakitas vagy Ctrl-C jelzes). */
    port.c_iflag = 0;
    port.c_oflag = 0;
    port.c_lflag = 0;

    /* 8 adatbit, nincs paritas, 1 stopbit (8N1), vevo bekapcsolva, modemvonalak
     * figyelmen kivul hagyva. A BOTHER kell ahhoz, hogy az ispeed/ospeed
     * mezokben tetszoleges baud ratet adhassunk meg. */
    port.c_cflag &= ~(CBAUD | CSIZE | PARENB | CSTOPB);
    port.c_cflag |= BOTHER | CS8 | CREAD | CLOCAL;
    port.c_ispeed = (unsigned int)baud;
    port.c_ospeed = (unsigned int)baud;
    port.c_cc[VMIN] = 0;
    port.c_cc[VTIME] = 0;

    if (ioctl(fd, TCSETS2, &port) < 0) {
        int error = errno;
        close(fd);
        errno = error;
        return -1;
    }
    return fd;
}

/// @brief Elkuldi a jatekallast a kartyanak, ha valtozott a pont, elet vagy allapot.
void serial_send_state(int fd, const game_t *game)
{
    if (fd < 0)
        return;

    /* Megjegyezzuk a legutobb elkuldott ertekeket: az uto mozgatasanal ezek
     * nem valtoznak, igy feleslegesen nem spammeli a UART-ot es a kartya RX pufferet. */
    static int last_fd = -1;
    static int last_score = -1;
    static int last_lives = -1;
    static game_state_t last_state = READY;

    if (fd == last_fd && game->score == last_score &&
        game->lives == last_lives && game->state == last_state)
        return;

    const char states[] = {
        PROTO_STATE_RUNNING, PROTO_STATE_RUNNING, PROTO_STATE_PAUSED,
        PROTO_STATE_WIN, PROTO_STATE_GAMEOVER
    };
    /* A T1 sor marad a protokoll kompatibilitasa miatt (a kartya ismeri a T prefixet). */
    char message[64];
    int size = snprintf(message, sizeof(message), "%c%d\n%c%d\n%c1\n%c%c\n",
                        PROTO_SCORE, game->score, PROTO_LIVES, game->lives,
                        PROTO_LEVEL, PROTO_STATE, states[game->state]);
    if (size <= 0 || (size_t)size >= sizeof(message))
        return;

    /* Mivel O_NONBLOCK a port, ha epp tele lenne a kernel TX puffere, a write()
     * EAGAIN-t adhat: ilyenkor poll()-lal varunk max 50 ms-ot, hogy egyben menjen ki. */
    for (int sent = 0; sent < size;) {
        ssize_t written = write(fd, message + sent, (size_t)(size - sent));
        if (written < 0) {
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                struct pollfd pfd = {.fd = fd, .events = POLLOUT};
                if (poll(&pfd, 1, 50) > 0 && (pfd.revents & POLLOUT))
                    continue;
            }
            return;
        }
        if (written == 0)
            return;
        sent += (int)written;
    }

    last_fd = fd;
    last_score = game->score;
    last_lives = game->lives;
    last_state = game->state;
}
