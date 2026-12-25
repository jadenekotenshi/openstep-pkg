/*
 * The rest of what tmux and libevent need on OPENSTEP, read after
 * openstep-shim.h.  Everything is reached through macros; the functions are in
 * openstep-tmux.c, and those that need the kernel's struct termios in
 * openstep-tty.c.  Public domain.
 */
#ifndef OSTEP_TMUX_H
#define OSTEP_TMUX_H

#include <sys/param.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <sys/ioctl.h>
#include <sys/file.h>
#include <netinet/in.h>
#include <grp.h>
#include <pwd.h>
#include <math.h>
#include <locale.h>
#undef setlocale
#ifdef NeXT
#include <sgtty.h>
#endif

#include "openstep-termios.h"

/* Types the system headers lack. */
#undef id_t
#undef socklen_t
#undef uintmax_t
#define id_t int
#define socklen_t int
#define uintmax_t unsigned long long
/* <sys/termios.h> declares one, for the kernel's struct termios; tmux has its own. */
#define cfmakeraw ot_cfmakeraw

/* Constants the system headers lack, or hide without _POSIX_SOURCE. */
#include <limits.h>
#include <errno.h>
#ifndef RE_DUP_MAX
#define RE_DUP_MAX 255
#endif
#ifndef CHARCLASS_NAME_MAX
#define CHARCLASS_NAME_MAX 14
#endif
#ifndef ULLONG_MAX
#define ULLONG_MAX 18446744073709551615ULL
#endif
#ifndef EOVERFLOW
#define EOVERFLOW ERANGE
#endif
#ifndef EBADMSG
#define EBADMSG EINVAL
#endif
#ifndef SHUT_WR
#define SHUT_WR 1
#endif
#ifndef STDIN_FILENO
#define STDIN_FILENO 0
#endif
#ifndef STDOUT_FILENO
#define STDOUT_FILENO 1
#endif
#ifndef STDERR_FILENO
#define STDERR_FILENO 2
#endif
#ifndef _POSIX_VDISABLE
#define _POSIX_VDISABLE 0377
#endif
/* The system's are for a union wait; waitpid() gives an int here. */
#undef WIFSTOPPED
#undef WSTOPSIG
#define WIFSTOPPED(s) (((s) & 0xff) == 0x7f)
#define WSTOPSIG(s) (((s) >> 8) & 0xff)

/* wchar_t is 16 bits here, too few for Unicode. */
#undef wchar_t
#define wchar_t ot_wchar_t
typedef int ot_wchar_t;
#undef WCHAR_MAX
#define WCHAR_MAX 2147483647
#undef MB_LEN_MAX
#define MB_LEN_MAX 16
#undef MB_CUR_MAX
#define MB_CUR_MAX 4
#define mbtowc utf8proc_mbtowc
#define wctomb utf8proc_wctomb
/* There are no locales; tmux insists on a UTF-8 one. */
#define setlocale(category, name) "C"
#define nl_langinfo(item) "UTF-8"

/* Signals, on sigvec(). */
#undef sigaction
#undef sa_handler
#undef sigset_t
#undef sigemptyset
#undef sigfillset
#undef sigaddset
#undef sigprocmask
#undef SIG_BLOCK
#undef SIG_UNBLOCK
#undef SIG_SETMASK
#undef SA_RESTART
#define SIG_BLOCK 1
#define SIG_UNBLOCK 2
#define SIG_SETMASK 3
#define SA_RESTART 2
#define sigset_t ot_sigset_t
typedef unsigned int ot_sigset_t;
struct ot_sigaction {
    void (*sa_handler)(int);
    ot_sigset_t sa_mask;
    int sa_flags;
};
#define sigaction ot_sigaction
#define sigemptyset(s) (*(s) = 0, 0)
#define sigfillset(s) (*(s) = ~0U, 0)
#define sigaddset(s, n) (*(s) |= 1U << ((n) - 1), 0)
#define sigprocmask ot_sigprocmask
int ot_sigaction(int, const struct ot_sigaction *, struct ot_sigaction *);
int ot_sigprocmask(int, const ot_sigset_t *, ot_sigset_t *);

/* Processes and terminals. */
#undef setpgid
#define setsid ot_setsid
#define setpgid ot_setpgid
#define tcgetpgrp ot_tcgetpgrp
#define forkpty ot_forkpty
pid_t ot_setsid(void);
int ot_setpgid(pid_t, pid_t);
pid_t ot_tcgetpgrp(int);
struct winsize;
pid_t ot_forkpty(int *, char *, struct termios *, struct winsize *);
#ifndef O_NOCTTY
#define O_NOCTTY 0
#endif

/* Descriptor passing: 4.3BSD has msg_accrights and no control messages.
   compat/imsg-buffer.c is patched to call these. */
ssize_t ot_sendmsg_fd(int, struct iovec *, int, int);
ssize_t ot_recvmsg_fd(int, struct iovec *, int, int *);
#undef IOV_MAX
#define IOV_MAX 16

/* struct sockaddr_storage, for the Unix and IPv4 addresses there are. */
#undef sockaddr_storage
#define sockaddr_storage ot_sockaddr_storage
struct ot_sockaddr_storage {
    unsigned short ss_family;
    char ss_pad[122];
    long ss_align;
};
#ifndef AF_LOCAL
#define AF_LOCAL AF_UNIX
#endif

/* Library functions. */
#undef strdup
#define strdup ot_strdup
#define realpath ot_realpath
#define basename ot_basename
#define dirname ot_dirname
#define localtime_r ot_localtime_r
#define gmtime_r ot_gmtime_r
#define ctime_r ot_ctime_r
#define usleep ot_usleep
#define unsetenv ot_unsetenv
#undef round
#define round(x) floor((x) + 0.5)
#define fseeko(f, o, w) fseek(f, (long) (o), w)
#define ftello(f) ((off_t) ftell(f))
char *ot_strdup(const char *);
char *ot_realpath(const char *, char *);
char *ot_basename(char *);
char *ot_dirname(char *);
struct tm *ot_localtime_r(const time_t *, struct tm *);
struct tm *ot_gmtime_r(const time_t *, struct tm *);
char *ot_ctime_r(const time_t *, char *);
int ot_usleep(unsigned int);
int ot_unsetenv(const char *);
/* Only for IPv6 scopes. */
#define if_nametoindex ot_if_nametoindex
unsigned int ot_if_nametoindex(const char *);

#endif
