/// @file
/// @brief Linuxos Arkanoid-modul.

#include <asm/termbits.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "protocol.h"
#include "serial.h"

/// @brief Megnyitja es beallitja a soros eszkozt.
int serial_open(const char *device, int baud)
{
    int fd = open(device, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0)
        return -1;

    /* 8 adatbit, nincs paritas, 1 stopbit. A tty nyers bajtokat ad. */
    struct termios2 port = {0};
    port.c_cflag = BOTHER | CS8 | CREAD | CLOCAL;
    port.c_ispeed = baud;
    port.c_ospeed = baud;
    if (ioctl(fd, TCSETS2, &port) < 0) {
        int error = errno;
        close(fd);
        errno = error;
        return -1;
    }
    return fd;
}

/// @brief Elkuldi az aktualis jatekallapotot a soros eszkoznek.
void serial_send_state(int fd, const game_t *game)
{
    if (fd < 0)
        return;

    const char states[] = {
        PROTO_STATE_RUNNING, PROTO_STATE_RUNNING, PROTO_STATE_PAUSED,
        PROTO_STATE_WIN, PROTO_STATE_GAMEOVER
    };
    /* Szandekosan marad a T1 sor, hogy a kartya protokollja azonos legyen. */
    char message[64];
    int size = snprintf(message, sizeof(message), "%c%d\n%c%d\n%c1\n%c%c\n",
                        PROTO_SCORE, game->score, PROTO_LIVES, game->lives,
                        PROTO_LEVEL, PROTO_STATE, states[game->state]);
    if (size <= 0 || (size_t)size >= sizeof(message))
        return;

    for (int sent = 0; sent < size;) {
        ssize_t written = write(fd, message + sent, (size_t)(size - sent));
        if (written < 0 && errno == EINTR)
            continue;
        if (written <= 0)
            return;
        sent += (int)written;
    }
}
