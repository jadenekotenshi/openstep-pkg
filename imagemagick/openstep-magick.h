/*
 * What ImageMagick needs on OPENSTEP besides openstep-shim.h and
 * openstep-extra.h.  The functions are in openstep-magick.c.  Public domain.
 */
#ifndef OSTEP_MAGICK_H
#define OSTEP_MAGICK_H

#include <sys/param.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <locale.h>
#include <pwd.h>

#ifndef STDIN_FILENO
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#endif

/* What limits.h, errno.h and math.h may lack. */
#include <limits.h>
#include <errno.h>
#ifndef LLONG_MAX
#define LLONG_MAX 9223372036854775807LL
#define LLONG_MIN (-LLONG_MAX - 1LL)
#define ULLONG_MAX 18446744073709551615ULL
#endif
/* ssize_t and ptrdiff_t have 32 bits here, as int or as long. */
#ifndef SSIZE_MAX
#define SSIZE_MAX LONG_MAX
#endif
#ifndef PTRDIFF_MAX
#define PTRDIFF_MAX LONG_MAX
#endif
#ifndef S_ISCHR
#define S_ISCHR(mode) (((mode) & S_IFMT) == S_IFCHR)
#endif
#include <math.h>
#ifndef isless
#define isless(x, y) ((x) < (y))
#endif
#ifndef EOVERFLOW
#define EOVERFLOW ERANGE
#endif
#undef fmax
#undef fmin
#define fmax ostep_fmax
#define fmin ostep_fmin
static inline double ostep_fmax(double a, double b) { return a != a || b > a ? b : a; }
static inline double ostep_fmin(double a, double b) { return a != a || b < a ? b : a; }

/* What HP-UX calls it; without X11's headers nothing says so. */
#ifndef XFD_SET
#define XFD_SET fd_set
#endif

/* sysconf(), for the size of the memory, of a page and of the file table. */
#undef _SC_PHYS_PAGES
#undef _SC_PAGE_SIZE
#undef _SC_OPEN_MAX
#undef _SC_CLK_TCK
#define _SC_PHYS_PAGES 1001
#define _SC_PAGE_SIZE 1002
#define _SC_OPEN_MAX 1003
#define _SC_CLK_TCK 1004
#define sysconf ostep_sysconf
long ostep_sysconf(int);

/* utime() on utimes(). */
#define utimbuf ostep_utimbuf
#define utime ostep_utime
struct ostep_utimbuf {
    time_t actime;
    time_t modtime;
};
int ostep_utime(const char *, const struct ostep_utimbuf *);

/*
 * The headers hide lseek(), and ImageMagick's offsets have 64 bits: without a prototype
 * they would be passed as they are, and what follows them end up in the wrong place.
 */
#define lseek ostep_lseek
long ostep_lseek(int, long, int);

/* End with the signal that came, not with the abort() ImageMagick makes of a crash. */
void ostep_crash(int);

/* The system's realpath() cannot allocate the result, and crashes when asked to. */
#undef realpath
#define realpath ostep_realpath
char *ostep_realpath(const char *, char *);

/* usleep() is here, but not the type of its argument, nor a prototype. */
#define useconds_t ostep_useconds_t
typedef unsigned int ostep_useconds_t;

#undef strdup
#define strdup ostep_strdup
char *ostep_strdup(const char *);

#endif
