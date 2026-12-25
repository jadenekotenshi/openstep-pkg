/*
 * The rest of what htop needs on OPENSTEP, read after openstep-shim.h.  The
 * functions are in openstep-htop.c.  Public domain.
 */
#ifndef OSTEP_HTOP_H
#define OSTEP_HTOP_H

#include <sys/param.h>
#include <sys/file.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/ioctl.h>
#include <math.h>
#include <time.h>
#include <pwd.h>
#include <locale.h>

/* C99's comparisons and rounding. */
#undef NAN
#undef isnan
#undef isgreater
#undef isgreaterequal
#undef isless
#define NAN __builtin_nanf("")
#define isnan(x) __builtin_isnan(x)
#define isgreater(a, b) __builtin_isgreater(a, b)
#define isgreaterequal(a, b) __builtin_isgreaterequal(a, b)
#define isless(a, b) __builtin_isless(a, b)
#define floorf(x) ((float) floor(x))
#define round(x) ot_round(x)
#define lround(x) ((long) ot_round(x))
static __attribute__((unused)) double
ot_round(double x)
{
    return x < 0 ? -floor(-x + 0.5) : floor(x + 0.5);
}

/* Signals, on sigvec(). */
#undef sigaction
#undef sa_handler
#undef sigset_t
#undef sigemptyset
#undef SA_RESTART
#undef SA_RESETHAND
#undef SA_NODEFER
#define SA_RESTART 2
#define SA_RESETHAND 0
#define SA_NODEFER 0
#define sigset_t ot_sigset_t
typedef unsigned int ot_sigset_t;
struct ot_sigaction {
    void (*sa_handler)(int);
    ot_sigset_t sa_mask;
    int sa_flags;
};
#define sigaction ot_sigaction
#define sigemptyset(s) (*(s) = 0, 0)
int ot_sigaction(int, const struct ot_sigaction *, struct ot_sigaction *);

/* Files.  htop replaces its settings file by rename(), never through a link. */
#ifndef O_NOCTTY
#define O_NOCTTY 0
#endif
#undef O_NOFOLLOW
#define O_NOFOLLOW 0
#ifndef STDIN_FILENO
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#endif

/* Library functions. */
#undef strdup
#undef strndup
#undef strncasecmp
#undef strtok_r
#undef stpcpy
#define strdup ot_strdup
#define strndup ot_strndup
#define strncasecmp ot_strncasecmp
#define strcasestr ot_strcasestr
#define strtok_r ot_strtok_r
#define stpcpy ot_stpcpy
#define vasprintf ot_vasprintf
#define realpath ot_realpath
#define localtime_r ot_localtime_r
char *ot_strdup(const char *);
char *ot_strndup(const char *, size_t);
int ot_strncasecmp(const char *, const char *, size_t);
char *ot_strcasestr(const char *, const char *);
char *ot_strtok_r(char *, const char *, char **);
char *ot_stpcpy(char *, const char *);
int ot_vasprintf(char **, const char *, va_list);
char *ot_realpath(const char *, char *);
struct tm *ot_localtime_r(const time_t *, struct tm *);

#endif
