/*
 * The kernel implements the termios ioctls, but the library lacks the functions
 * and only _POSIX_SOURCE shows the declarations.  Compiled by itself, with
 * -D_POSIX_SOURCE -D_NEXT_SOURCE and without the other headers of this port.
 * Public domain.
 */
#include <sys/types.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <errno.h>
#include <string.h>

#define OSTEP_REAL_TERMIOS
#include "openstep-termios.h"

#if defined(NeXT) && !defined(OSTEP_RIG)
#define tcgetattr(fd, t) ioctl(fd, TIOCGETA, t)
#define tcsetattr(fd, how, t) ioctl(fd, how, t)
#define OT_NOW TIOCSETA
#define OT_DRAIN TIOCSETAW
#define OT_FLUSH TIOCSETAF
#else
#define OT_NOW TCSANOW
#define OT_DRAIN TCSADRAIN
#define OT_FLUSH TCSAFLUSH
#endif

#define GET(n, f) if (t.FIELD & f) o->FIELD |= 1u << n;
#define SET(n, f) if (o->FIELD & (1u << n)) t.FIELD |= f; else t.FIELD &= ~f;
#define GETC(n, c) o->c_cc[n] = t.c_cc[c];
#define SETC(n, c) t.c_cc[c] = o->c_cc[n];

int
ot_tcgetattr(int fd, struct ot_termios *o)
{
    struct termios t;

    if (tcgetattr(fd, &t) < 0)
        return -1;
    memset(o, 0, sizeof *o);
#define FIELD c_iflag
    OT_IFLAGS(GET)
#undef FIELD
#define FIELD c_oflag
    OT_OFLAGS(GET)
#undef FIELD
#define FIELD c_lflag
    OT_LFLAGS(GET)
#undef FIELD
    OT_CCS(GETC)
    /* VMIN and VTIME may share slots with VEOF and VEOL. */
    return 0;
}

int
ot_tcsetattr(int fd, int how, const struct ot_termios *o)
{
    struct termios t;

    /* Whatever has no number here keeps its value. */
    if (tcgetattr(fd, &t) < 0)
        return -1;
#define FIELD c_iflag
    OT_IFLAGS(SET)
#undef FIELD
#define FIELD c_oflag
    OT_OFLAGS(SET)
#undef FIELD
#define FIELD c_lflag
    OT_LFLAGS(SET)
#undef FIELD
    if (VMIN == VEOF && (t.c_lflag & ICANON)) {
        OT_CCS(SETC)
        t.c_cc[VEOF] = o->c_cc[4];
        t.c_cc[VEOL] = o->c_cc[5];
    } else {
        OT_CCS(SETC)
    }
    return tcsetattr(fd, how == 0 ? OT_NOW : how == 1 ? OT_DRAIN : OT_FLUSH, &t);
}

int
ot_tcflush(int fd, int queue)
{
#if defined(NeXT) && !defined(OSTEP_RIG)
    /* FREAD is 1 and FWRITE is 2, as the queues are numbered. */
    return ioctl(fd, TIOCFLUSH, &queue);
#else
    return tcflush(fd, queue == 1 ? TCIFLUSH : queue == 2 ? TCOFLUSH : TCIOFLUSH);
#endif
}
