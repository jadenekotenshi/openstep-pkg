/*
 * struct termios for a program that includes <sgtty.h>, by way of <curses.h> or
 * <sys/ioctl.h>, whose macros share names (ECHO, TOSTOP) but not values with
 * <termios.h>.  Flags are numbered here and translated in openstep-tty.c.
 */
#ifndef OSTEP_TERMIOS_H
#define OSTEP_TERMIOS_H

#define OT_IFLAGS(X) X(0, IGNBRK) X(1, BRKINT) X(2, IGNPAR) X(3, PARMRK) \
    X(4, INPCK) X(5, ISTRIP) X(6, INLCR) X(7, IGNCR) X(8, ICRNL) X(9, IXON) \
    X(10, IXOFF)
#define OT_OFLAGS(X) X(0, OPOST)
#define OT_LFLAGS(X) X(0, ISIG) X(1, ICANON) X(2, ECHO) X(3, ECHOE) \
    X(4, ECHOK) X(5, ECHONL) X(6, NOFLSH) X(7, TOSTOP) X(8, IEXTEN)
#define OT_CCS(X) X(0, VINTR) X(1, VQUIT) X(2, VERASE) X(3, VKILL) X(4, VEOF) \
    X(5, VEOL) X(6, VSTART) X(7, VSTOP) X(8, VSUSP) X(9, VMIN) X(10, VTIME)

#define OT_NCCS 11
struct ot_termios {
    unsigned int c_iflag, c_oflag, c_cflag, c_lflag;
    unsigned char c_cc[OT_NCCS];
};

int ot_tcgetattr(int, struct ot_termios *);
int ot_tcsetattr(int, int, const struct ot_termios *);
int ot_tcflush(int, int);

#ifndef OSTEP_REAL_TERMIOS
#undef IGNBRK
#undef BRKINT
#undef IGNPAR
#undef PARMRK
#undef INPCK
#undef ISTRIP
#undef INLCR
#undef IGNCR
#undef ICRNL
#undef IXON
#undef IXOFF
#undef IXANY
#undef IMAXBEL
#undef OPOST
#undef ONLCR
#undef OCRNL
#undef ONLRET
#undef ISIG
#undef ICANON
#undef ECHO
#undef ECHOE
#undef ECHOK
#undef ECHONL
#undef NOFLSH
#undef TOSTOP
#undef IEXTEN
#undef ECHOPRT
#undef ECHOKE
#undef ECHOCTL
#undef CREAD
#undef CS8
#undef HUPCL
#undef CSIZE
#undef PARENB
#define IGNBRK (1 << 0)
#define BRKINT (1 << 1)
#define IGNPAR (1 << 2)
#define PARMRK (1 << 3)
#define INPCK (1 << 4)
#define ISTRIP (1 << 5)
#define INLCR (1 << 6)
#define IGNCR (1 << 7)
#define ICRNL (1 << 8)
#define IXON (1 << 9)
#define IXOFF (1 << 10)
#define OPOST (1 << 0)
#define ISIG (1 << 0)
#define ICANON (1 << 1)
#define ECHO (1 << 2)
#define ECHOE (1 << 3)
#define ECHOK (1 << 4)
#define ECHONL (1 << 5)
#define NOFLSH (1 << 6)
#define TOSTOP (1 << 7)
#define IEXTEN (1 << 8)
/* Not in every <termios.h>: left as the kernel has them. */
#define IXANY 0
#define IMAXBEL 0
#define ONLCR 0
#define OCRNL 0
#define ONLRET 0
#define ECHOPRT 0
#define ECHOKE 0
#define ECHOCTL 0
/* The line's own settings (speed, size, parity) are never changed. */
#define CREAD 0
#define CS8 0
#define HUPCL 0
#define CSIZE 0
#define PARENB 0
#undef VINTR
#undef VQUIT
#undef VERASE
#undef VKILL
#undef VEOF
#undef VEOL
#undef VSTART
#undef VSTOP
#undef VSUSP
#undef VMIN
#undef VTIME
#define VERASE 2
#define VMIN 9
#define VTIME 10
#undef TCSANOW
#undef TCSADRAIN
#undef TCSAFLUSH
#undef TCIFLUSH
#undef TCOFLUSH
#undef TCIOFLUSH
#define TCSANOW 0
#define TCSADRAIN 1
#define TCSAFLUSH 2
#define TCIFLUSH 1
#define TCOFLUSH 2
#define TCIOFLUSH 3
#define cc_t unsigned char
#define termios ot_termios
#define tcgetattr ot_tcgetattr
#define tcsetattr ot_tcsetattr
#define tcflush ot_tcflush
#define cfgetispeed(t) 0
#define cfgetospeed(t) 0
#define cfsetispeed(t, s) ((void) (s), 0)
#define cfsetospeed(t, s) ((void) (s), 0)
#endif
#endif
