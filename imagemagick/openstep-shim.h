/*
 * What this C99/POSIX program needs and the OPENSTEP libc and headers lack.
 *
 * The build reads this header first in every source file (-include) and puts
 * empty <stdint.h>, <inttypes.h>, <poll.h>, <spawn.h> and <sys/utsname.h> on the
 * include path, so everything they would supply comes from here.  All functions
 * are static and reached through macros: nothing can clash with libc.  They use
 * only BSD calls, so the same code can be compiled and tested on Linux.
 *
 * The samurai and muon packages carry identical copies.  Public domain.
 */
#ifndef OSTEP_SHIM_H
#define OSTEP_SHIM_H

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define OSTEP_UNUSED __attribute__((unused))

/* Types: the build probes for each one, as a typedef cannot be tested for here. */
#ifdef OSTEP_NEED_INT8_T
typedef signed char int8_t;
#endif
#ifdef OSTEP_NEED_INT16_T
typedef short int16_t;
#endif
#ifdef OSTEP_NEED_INT32_T
typedef int int32_t;
#endif
#ifdef OSTEP_NEED_INT64_T
typedef long long int64_t;
#endif
#ifdef OSTEP_NEED_UINT8_T
typedef unsigned char uint8_t;
#endif
#ifdef OSTEP_NEED_UINT16_T
typedef unsigned short uint16_t;
#endif
#ifdef OSTEP_NEED_UINT32_T
typedef unsigned int uint32_t;
#endif
#ifdef OSTEP_NEED_UINT64_T
typedef unsigned long long uint64_t;
#endif
#ifdef OSTEP_NEED_INTPTR_T
typedef long intptr_t;
#endif
#ifdef OSTEP_NEED_UINTPTR_T
typedef unsigned long uintptr_t;
#endif
#ifdef OSTEP_NEED_SSIZE_T
typedef int ssize_t;
#endif
#ifdef OSTEP_NEED_PID_T
typedef int pid_t;
#endif
#ifdef OSTEP_NEED_MODE_T
typedef unsigned short mode_t;
#endif

#ifndef INT8_MAX
#define INT8_MAX 127
#define INT8_MIN (-128)
#endif
#ifndef UINT8_MAX
#define UINT8_MAX 255
#endif
#ifndef INT16_MAX
#define INT16_MAX 32767
#define INT16_MIN (-32767 - 1)
#endif
#ifndef UINT16_MAX
#define UINT16_MAX 65535
#endif
#ifndef INT32_MAX
#define INT32_MAX 2147483647
#define INT32_MIN (-2147483647 - 1)
#endif
#ifndef UINT32_MAX
#define UINT32_MAX 4294967295U
#endif
#ifndef INT64_MAX
#define INT64_MAX 9223372036854775807LL
#define INT64_MIN (-9223372036854775807LL - 1)
#endif
#ifndef UINT64_MAX
#define UINT64_MAX 18446744073709551615ULL
#endif
#ifndef SIZE_MAX
#define SIZE_MAX 4294967295UL
#endif
#ifndef PRId64
#define PRId64 "lld"
#define PRIi64 "lli"
#define PRIu64 "llu"
#define PRIx64 "llx"
#define PRIX64 "llX"
#define PRId32 "d"
#define PRIu32 "u"
#define PRIx32 "x"
#endif

#ifndef PATH_MAX
#define PATH_MAX 1024
#endif
#ifndef FD_CLOEXEC
#define FD_CLOEXEC 1
#endif
#ifndef O_NONBLOCK
#define O_NONBLOCK FNDELAY
#endif
#ifndef S_IRUSR
#define S_IRUSR 0400
#endif
#ifndef S_IWUSR
#define S_IWUSR 0200
#endif
#ifndef S_IXUSR
#define S_IXUSR 0100
#endif
#ifndef S_IRWXU
#define S_IRWXU 0700
#endif
#ifndef S_IRGRP
#define S_IRGRP 0040
#endif
#ifndef S_IWGRP
#define S_IWGRP 0020
#endif
#ifndef S_IXGRP
#define S_IXGRP 0010
#endif
#ifndef S_IRWXG
#define S_IRWXG 0070
#endif
#ifndef S_IROTH
#define S_IROTH 0004
#endif
#ifndef S_IWOTH
#define S_IWOTH 0002
#endif
#ifndef S_IXOTH
#define S_IXOTH 0001
#endif
#ifndef S_IRWXO
#define S_IRWXO 0007
#endif
#ifndef S_ISUID
#define S_ISUID 04000
#endif
#ifndef S_ISGID
#define S_ISGID 02000
#endif
#ifndef S_ISVTX
#define S_ISVTX 01000
#endif
#ifndef F_OK
#define F_OK 0
#endif
#ifndef X_OK
#define X_OK 1
#endif
#ifndef W_OK
#define W_OK 2
#endif
#ifndef R_OK
#define R_OK 4
#endif
#ifndef SEEK_SET
#define SEEK_SET 0
#endif
#ifndef SEEK_CUR
#define SEEK_CUR 1
#endif
#ifndef SEEK_END
#define SEEK_END 2
#endif
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & S_IFMT) == S_IFDIR)
#endif
#ifndef S_ISREG
#define S_ISREG(m) (((m) & S_IFMT) == S_IFREG)
#endif
#ifndef S_ISLNK
#define S_ISLNK(m) (((m) & S_IFMT) == S_IFLNK)
#endif

/* The BSD <sys/wait.h> macros take a "union wait"; these take an int. */
#undef WIFEXITED
#undef WEXITSTATUS
#undef WIFSIGNALED
#undef WTERMSIG
#define WIFEXITED(s) (((s) & 0x7f) == 0)
#define WEXITSTATUS(s) (((s) >> 8) & 0xff)
#define WIFSIGNALED(s) (((s) & 0x7f) != 0 && ((s) & 0x7f) != 0x7f)
#define WTERMSIG(s) ((s) & 0x7f)
#ifndef WNOHANG
#define WNOHANG 1
#endif


struct ostep_out {
    char *buf;
    size_t size;	/* room for characters, excluding the terminator */
    size_t len;		/* characters produced so far */
};

static OSTEP_UNUSED void
ostep_put(struct ostep_out *o, char c)
{
    if (o->len < o->size)
        o->buf[o->len] = c;
    o->len++;
}

static OSTEP_UNUSED void
ostep_pad(struct ostep_out *o, char c, int n)
{
    while (n-- > 0)
        ostep_put(o, c);
}

static OSTEP_UNUSED void
ostep_puts(struct ostep_out *o, const char *s, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++)
        ostep_put(o, s[i]);
}

static OSTEP_UNUSED int
ostep_vsnprintf(char *buf, size_t size, const char *fmt, va_list ap)
{
    struct ostep_out o;
    const char *p = fmt;

    o.buf = buf;
    o.size = size > 0 ? size - 1 : 0;
    o.len = 0;

    while (*p != 0) {
        int left = 0, plus = 0, space = 0, alt = 0, zero = 0;
        int width = 0, prec = -1, lmod = 0, conv, n;
        char digits[80], fspec[40], tmp[4096];
        const char *str;
        size_t slen, dlen;
        int signchar, i;

        if (*p != '%') {
            ostep_put(&o, *p++);
            continue;
        }
        p++;
        for (;; p++) {
            if (*p == '-') left = 1;
            else if (*p == '+') plus = 1;
            else if (*p == ' ') space = 1;
            else if (*p == '#') alt = 1;
            else if (*p == '0') zero = 1;
            else break;
        }
        if (*p == '*') {
            width = va_arg(ap, int);
            if (width < 0) {
                left = 1;
                width = -width;
            }
            p++;
        } else {
            while (*p >= '0' && *p <= '9') {
                if (width < 100000)
                    width = width * 10 + (*p - '0');
                p++;
            }
        }
        if (*p == '.') {
            p++;
            prec = 0;
            if (*p == '*') {
                prec = va_arg(ap, int);
                p++;
            } else {
                while (*p >= '0' && *p <= '9') {
                    if (prec < 100000)
                        prec = prec * 10 + (*p - '0');
                    p++;
                }
            }
        }
        /* lmod: 1 hh, 2 h, 3 l, 4 ll (also q, j), 5 z/t (pointer sized), 6 L */
        for (;; p++) {
            if (*p == 'h') lmod = (lmod == 2) ? 1 : 2;
            else if (*p == 'l') lmod = (lmod == 3) ? 4 : 3;
            else if (*p == 'q' || *p == 'j') lmod = 4;
            else if (*p == 'z' || *p == 't') lmod = 5;
            else if (*p == 'L') lmod = 6;
            else break;
        }
        conv = *p;
        if (conv == 0)
            break;
        p++;

        switch (conv) {
        case '%':
            ostep_put(&o, '%');
            break;
        case 'c':
            n = va_arg(ap, int);
            if (!left)
                ostep_pad(&o, ' ', width - 1);
            ostep_put(&o, (char) n);
            if (left)
                ostep_pad(&o, ' ', width - 1);
            break;
        case 's':
            str = va_arg(ap, const char *);
            if (str == NULL)
                str = "(null)";
            slen = 0;
            while ((prec < 0 || (int) slen < prec) && str[slen] != 0)
                slen++;
            if (!left)
                ostep_pad(&o, ' ', width - (int) slen);
            ostep_puts(&o, str, slen);
            if (left)
                ostep_pad(&o, ' ', width - (int) slen);
            break;
        case 'd': case 'i': case 'u': case 'o': case 'x': case 'X': case 'p': {
            unsigned long long v;
            int neg = 0, base = 10, upper = (conv == 'X');
            int isptr = (conv == 'p');
            int sgn = (conv == 'd' || conv == 'i');

            if (isptr) {
                v = (unsigned long long) (unsigned long) va_arg(ap, void *);
                base = 16;
                alt = 1;
            } else if (sgn) {
                long long sv;
                if (lmod == 4) sv = va_arg(ap, long long);
                else if (lmod == 3 || lmod == 5) sv = va_arg(ap, long);
                else {
                    sv = va_arg(ap, int);
                    if (lmod == 1) sv = (signed char) sv;
                    else if (lmod == 2) sv = (short) sv;
                }
                if (sv < 0) {
                    neg = 1;
                    v = 0ULL - (unsigned long long) sv;
                } else
                    v = (unsigned long long) sv;
            } else {
                if (lmod == 4) v = va_arg(ap, unsigned long long);
                else if (lmod == 3 || lmod == 5) v = va_arg(ap, unsigned long);
                else {
                    v = va_arg(ap, unsigned int);
                    if (lmod == 1) v = (unsigned char) v;
                    else if (lmod == 2) v = (unsigned short) v;
                }
                if (conv == 'o') base = 8;
                else if (conv == 'x' || conv == 'X') base = 16;
            }
            dlen = 0;
            if (v == 0 && prec == 0) {
                /* no digits at all */
            } else {
                do {
                    int d = (int) (v % (unsigned) base);
                    digits[dlen++] = (char) (d < 10 ? '0' + d :
                        (upper ? 'A' : 'a') + d - 10);
                    v /= (unsigned) base;
                } while (v != 0 && dlen < sizeof digits);
            }
            {
                int zeros = 0, prefixlen = 0;
                char prefix[3];

                signchar = 0;
                if (sgn) {
                    if (neg) signchar = '-';
                    else if (plus) signchar = '+';
                    else if (space) signchar = ' ';
                }
                if (alt && base == 16 && (isptr || dlen > 0) &&
                    !(dlen == 1 && digits[0] == '0' && !isptr)) {
                    prefix[prefixlen++] = '0';
                    prefix[prefixlen++] = upper ? 'X' : 'x';
                }
                if (prec >= 0) {
                    if ((int) dlen < prec)
                        zeros = prec - (int) dlen;
                    zero = 0;
                }
                if (alt && base == 8 && zeros == 0 &&
                    (dlen == 0 || digits[dlen - 1] != '0'))
                    zeros = 1;
                n = (int) dlen + zeros + prefixlen + (signchar ? 1 : 0);
                if (zero && !left && width > n) {
                    zeros += width - n;
                    n = width;
                }
                if (!left)
                    ostep_pad(&o, ' ', width - n);
                if (signchar)
                    ostep_put(&o, (char) signchar);
                for (i = 0; i < prefixlen; i++)
                    ostep_put(&o, prefix[i]);
                ostep_pad(&o, '0', zeros);
                for (i = (int) dlen - 1; i >= 0; i--)
                    ostep_put(&o, digits[i]);
                if (left)
                    ostep_pad(&o, ' ', width - n);
            }
            break;
        }
        case 'e': case 'E': case 'f': case 'F': case 'g': case 'G': {
            /* hand floating point to sprintf, with width and precision capped
             * so the result always fits in tmp */
            char *q = fspec;
            int w = width > 1000 ? 1000 : width;
            int pr = prec > 500 ? 500 : prec;
            int fc = conv;

            *q++ = '%';
            if (left) *q++ = '-';
            if (plus) *q++ = '+';
            if (space) *q++ = ' ';
            if (alt) *q++ = '#';
            if (zero) *q++ = '0';
            if (w > 0) { sprintf(q, "%d", w); q += strlen(q); }
            if (pr >= 0) { *q++ = '.'; sprintf(q, "%d", pr); q += strlen(q); }
            if (fc == 'F') fc = 'f';
            if (lmod == 6) {
                long double ld = va_arg(ap, long double);
                *q++ = 'L'; *q++ = (char) fc; *q = 0;
                sprintf(tmp, fspec, ld);
            } else {
                double d = va_arg(ap, double);
                *q++ = (char) fc; *q = 0;
                sprintf(tmp, fspec, d);
            }
            if (conv == 'F') {
                char *t;
                for (t = tmp; *t; t++)
                    if (*t == 'n' || *t == 'i') *t = (char) (*t - 32);
            }
            ostep_puts(&o, tmp, strlen(tmp));
            break;
        }
        default:
            /* unknown conversion: print it verbatim */
            ostep_put(&o, '%');
            ostep_put(&o, (char) conv);
            break;
        }
    }
    if (size > 0)
        buf[o.len < o.size ? o.len : o.size] = 0;
    return (int) o.len;
}

static OSTEP_UNUSED int
ostep_snprintf(char *buf, size_t size, const char *fmt, ...)
{
    va_list ap;
    int r;

    va_start(ap, fmt);
    r = ostep_vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    return r;
}

/* The system's printf() family does not know %zu or %lld and returns 0 rather
   than a length, so format with the code above and write the result. */
static OSTEP_UNUSED int
ostep_vfprintf(FILE *f, const char *fmt, va_list ap)
{
    char small[512], *buf = small;
    va_list ap2;
    int n, ok;

    va_copy(ap2, ap);
    n = ostep_vsnprintf(small, sizeof(small), fmt, ap2);
    va_end(ap2);
    if (n >= (int) sizeof(small)) {
        buf = (char *) malloc(n + 1);
        if (buf == NULL)
            return -1;
        ostep_vsnprintf(buf, n + 1, fmt, ap);
    }
    ok = n == 0 || fwrite(buf, 1, n, f) == (size_t) n;
    if (buf != small)
        free(buf);
    return ok ? n : -1;
}

static OSTEP_UNUSED int
ostep_fprintf(FILE *f, const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = ostep_vfprintf(f, fmt, ap);
    va_end(ap);
    return n;
}

static OSTEP_UNUSED int
ostep_printf(const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = ostep_vfprintf(stdout, fmt, ap);
    va_end(ap);
    return n;
}

/* A size of 0 ("choose one") is newer than this stdio: always pass a buffer. */
static OSTEP_UNUSED int
ostep_setvbuf(FILE *f, char *buf, int mode, size_t size)
{
    if (buf == NULL && mode != _IONBF) {
        size = BUFSIZ;
        buf = (char *) malloc(size);
        if (buf == NULL)
            return -1;
    }
    return setvbuf(f, buf, mode, size);
}

static OSTEP_UNUSED unsigned long long
ostep_strtoull(const char *s, char **end, int base)
{
    const char *start = s;
    unsigned long long v = 0;
    int neg = 0, any = 0, over = 0, d;

    while (*s == ' ' || (*s >= '\t' && *s <= '\r'))
        s++;
    if (*s == '-' || *s == '+')
        neg = *s++ == '-';
    if ((base == 0 || base == 16) && s[0] == '0' && (s[1] == 'x' || s[1] == 'X') &&
        ((s[2] >= '0' && s[2] <= '9') || (s[2] >= 'a' && s[2] <= 'f') ||
         (s[2] >= 'A' && s[2] <= 'F'))) {
        s += 2;
        base = 16;
    } else if (base == 0)
        base = *s == '0' ? 8 : 10;
    for (;; s++) {
        if (*s >= '0' && *s <= '9')
            d = *s - '0';
        else if (*s >= 'a' && *s <= 'z')
            d = *s - 'a' + 10;
        else if (*s >= 'A' && *s <= 'Z')
            d = *s - 'A' + 10;
        else
            break;
        if (d >= base)
            break;
        any = 1;
        if (v > (~0ULL - d) / base)
            over = 1;
        else
            v = v * base + d;
    }
    if (end != NULL)
        *end = (char *) (any ? s : start);
    if (over) {
        errno = ERANGE;
        return ~0ULL;
    }
    return neg ? 0 - v : v;
}

static OSTEP_UNUSED long long
ostep_strtoll(const char *s, char **end, int base)
{
    const char *p = s;
    unsigned long long v, lim = 9223372036854775807ULL;
    int neg, saved = errno;

    while (*p == ' ' || (*p >= '\t' && *p <= '\r'))
        p++;
    neg = *p == '-';
    errno = 0;
    v = ostep_strtoull(s, end, base);
    if (errno == ERANGE)
        return neg ? -9223372036854775807LL - 1 : 9223372036854775807LL;
    errno = saved;
    if (neg)
        v = 0 - v;
    if (v > lim + neg) {
        errno = ERANGE;
        return neg ? -9223372036854775807LL - 1 : 9223372036854775807LL;
    }
    return neg ? (long long) (0 - v) : (long long) v;
}

/* realloc(NULL, n), and a size of 0 that must not look like a failure. */
static OSTEP_UNUSED void *
ostep_realloc(void *p, size_t n)
{
    if (n == 0)
        n = 1;
    return p == NULL ? malloc(n) : realloc(p, n);
}

extern char *getwd(char *);

static OSTEP_UNUSED char *
ostep_getcwd(char *buf, size_t size)
{
    char tmp[PATH_MAX > 4096 ? PATH_MAX : 4096];

    if (getwd(tmp) == NULL)
        return NULL;
    if (strlen(tmp) >= size) {
        errno = ERANGE;
        return NULL;
    }
    return strcpy(buf, tmp);
}

extern char **environ;

static OSTEP_UNUSED int
ostep_setenv(const char *name, const char *value, int overwrite)
{
    static char **owned;	/* the environ array, once it is ours to realloc */
    size_t len = strlen(name), n;
    char *entry, **env;

    if (!overwrite && getenv(name) != NULL)
        return 0;
    entry = (char *) malloc(len + strlen(value) + 2);
    if (entry == NULL)
        return -1;
    strcpy(entry, name);
    entry[len] = '=';
    strcpy(entry + len + 1, value);
    for (n = 0; environ[n] != NULL; n++) {
        if (strncmp(environ[n], name, len) == 0 && environ[n][len] == '=') {
            environ[n] = entry;
            return 0;
        }
    }
    env = (char **) malloc((n + 2) * sizeof(*env));
    if (env == NULL) {
        free(entry);
        return -1;
    }
    memcpy(env, environ, n * sizeof(*env));
    env[n] = entry;
    env[n + 1] = NULL;
    if (owned == environ)
        free(owned);
    environ = owned = env;
    return 0;
}

/* wait4() reports ECHILD for pid -1 here; wait3() is "any child". */
static OSTEP_UNUSED int
ostep_waitpid(int pid, int *status, int options)
{
    int st = 0, r;

    do {
        if (pid == -1)
            r = wait3((void *) &st, options, NULL);
        else
            r = wait4(pid, (void *) &st, options, NULL);
    } while (r < 0 && errno == EINTR);
    if (r > 0 && status != NULL)
        *status = st;
    return r;
}

/* BSD signal() keeps the handler installed and restarts system calls. */
#undef sa_handler
struct ostep_sigaction {
    void (*sa_handler)(int);
    int sa_flags;
};
#ifndef SA_RESTART
#define SA_RESTART 0
#endif

static OSTEP_UNUSED int
ostep_sigaction(int sig, const struct ostep_sigaction *act, void *old)
{
    (void) old;
    return signal(sig, act->sa_handler) == SIG_ERR ? -1 : 0;
}

static OSTEP_UNUSED const char *
ostep_strsignal(int sig)
{
    switch (sig) {
    case SIGHUP: return "Hangup";
    case SIGINT: return "Interrupt";
    case SIGQUIT: return "Quit";
    case SIGTERM: return "Terminated";
    }
    return "Unknown signal";
}

struct ostep_timespec {
    long tv_sec;
    long tv_nsec;
};
#undef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 1

static OSTEP_UNUSED int
ostep_clock_gettime(int clock, struct ostep_timespec *ts)
{
    struct timeval tv;

    (void) clock;
    if (gettimeofday(&tv, NULL) < 0)
        return -1;
    ts->tv_sec = tv.tv_sec;
    ts->tv_nsec = tv.tv_usec * 1000L;
    return 0;
}

static OSTEP_UNUSED int
ostep_nanosleep(const struct ostep_timespec *req, void *rem)
{
    struct timeval tv;

    (void) rem;
    tv.tv_sec = req->tv_sec + req->tv_nsec / 1000000000L;
    tv.tv_usec = req->tv_nsec % 1000000000L / 1000;
    return select(0, NULL, NULL, NULL, &tv);
}

struct ostep_pollfd {
    int fd;
    short events;
    short revents;
};
#undef POLLIN
#define POLLIN 1

/* poll() for reading, on select(); end of file counts as readable. */
static OSTEP_UNUSED int
ostep_poll(struct ostep_pollfd *fds, unsigned long nfds, int timeout)
{
    fd_set set;
    struct timeval tv;
    unsigned long i;
    int max = -1, n;

    FD_ZERO(&set);
    for (i = 0; i < nfds; i++) {
        fds[i].revents = 0;
        if (fds[i].fd < 0)
            continue;
        if (fds[i].fd >= FD_SETSIZE) {
            errno = EINVAL;
            return -1;
        }
        FD_SET(fds[i].fd, &set);
        if (fds[i].fd > max)
            max = fds[i].fd;
    }
    tv.tv_sec = timeout / 1000;
    tv.tv_usec = timeout % 1000 * 1000;
    n = select(max + 1, &set, NULL, NULL, timeout < 0 ? NULL : &tv);
    if (n <= 0)
        return n;
    for (i = 0, n = 0; i < nfds; i++) {
        if (fds[i].fd >= 0 && FD_ISSET(fds[i].fd, &set)) {
            fds[i].revents = POLLIN;
            n++;
        }
    }
    return n;
}

/* posix_spawn(), with as many file actions as samurai uses (and a few more). */
typedef struct {
    int n;
    struct {
        int fd, from, flags;	/* from: a descriptor, -1 close, -2 open path */
        const char *path;
    } a[8];
} ostep_spawn_actions;

static OSTEP_UNUSED int
ostep_spawn_add(ostep_spawn_actions *l, int fd, int from, const char *path, int flags)
{
    if (l->n == 8)
        return ENOMEM;
    l->a[l->n].fd = fd;
    l->a[l->n].from = from;
    l->a[l->n].path = path;
    l->a[l->n].flags = flags;
    l->n++;
    return 0;
}

static OSTEP_UNUSED int
ostep_spawn(pid_t *pid, const char *path, const ostep_spawn_actions *l,
    char *const argv[], char *const envp[])
{
    int i, fd, child;

    child = fork();
    if (child < 0)
        return errno;
    if (child > 0) {
        *pid = child;
        return 0;
    }
    for (i = 0; i < l->n; i++) {
        if (l->a[i].from == -1) {
            close(l->a[i].fd);
        } else if (l->a[i].from == -2) {
            fd = open(l->a[i].path, l->a[i].flags, 0);
            if (fd < 0)
                _exit(127);
            if (fd != l->a[i].fd) {
                if (dup2(fd, l->a[i].fd) < 0)
                    _exit(127);
                close(fd);
            }
        } else if (dup2(l->a[i].from, l->a[i].fd) < 0) {
            _exit(127);
        }
    }
    execve(path, (void *) argv, (void *) envp);
    _exit(127);
}

struct ostep_utsname {
    char sysname[16];
    char machine[16];
};

static OSTEP_UNUSED int
ostep_uname(struct ostep_utsname *u)
{
    strcpy(u->sysname, "openstep");
#if defined(__sparc__) || defined(sparc)
    strcpy(u->machine, "sparc");
#elif defined(__m68k__) || defined(m68k) || defined(mc68000)
    strcpy(u->machine, "m68k");
#else
    strcpy(u->machine, "i386");
#endif
    return 0;
}

/* Function-like, so that __attribute__((format(printf, ...))) is left alone. */
#define snprintf ostep_snprintf
/* Not in every version of this libc; the file name ends in XXXXXX. */
static __attribute__((unused)) int
ostep_mkstemp(char *name)
{
    static const char digits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
    static unsigned long count;
    char *x = name + strlen(name) - 6;
    int fd, i, tries;

    if (x < name || strcmp(x, "XXXXXX") != 0) {
        errno = EINVAL;
        return -1;
    }
    for (tries = 0; tries < 10000; tries++) {
        struct timeval tv;
        unsigned long v;

        gettimeofday(&tv, NULL);
        v = (unsigned long) getpid() * 7919UL + (unsigned long) tv.tv_sec * 31UL
            + (unsigned long) tv.tv_usec + count++ * 104729UL;
        for (i = 0; i < 6; i++, v /= 36)
            x[i] = digits[v % 36];
        fd = open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
        if (fd >= 0 || errno != EEXIST)
            return fd;
    }
    return -1;
}

static __attribute__((unused)) int
ostep_isblank(int c)
{
    return c == ' ' || c == '\t';
}

#undef isblank
#define isblank ostep_isblank
#define mkstemp ostep_mkstemp
#define vsnprintf ostep_vsnprintf
#undef printf
#undef fprintf
#undef vfprintf
#define printf(...) ostep_printf(__VA_ARGS__)
#define fprintf(...) ostep_fprintf(__VA_ARGS__)
#define vfprintf(f, fmt, ap) ostep_vfprintf(f, fmt, ap)
#define setvbuf ostep_setvbuf
#undef strtoull
#undef strtoll
#undef strtof
#define strtoull ostep_strtoull
#define strtoll ostep_strtoll
#define strtof(s, end) ((float) strtod(s, end))
#define realloc ostep_realloc
#define getcwd ostep_getcwd
#define setenv ostep_setenv
#define waitpid ostep_waitpid
#define sigaction ostep_sigaction
#define strsignal ostep_strsignal
#undef raise
#define raise(sig) kill(getpid(), sig)
#define timespec ostep_timespec
#define clock_gettime ostep_clock_gettime
#define nanosleep ostep_nanosleep
#define pollfd ostep_pollfd
#define poll ostep_poll
#define utsname ostep_utsname
#define uname ostep_uname
#define posix_spawn_file_actions_t ostep_spawn_actions
#define posix_spawn_file_actions_init(l) ((l)->n = 0)
#define posix_spawn_file_actions_destroy(l) ((void) (l))
#define posix_spawn_file_actions_addclose(l, fd) ostep_spawn_add(l, fd, -1, NULL, 0)
#define posix_spawn_file_actions_adddup2(l, from, fd) ostep_spawn_add(l, fd, from, NULL, 0)
#define posix_spawn_file_actions_addopen(l, fd, path, flags, mode) \
    ostep_spawn_add(l, fd, -2, path, flags)
#define posix_spawn(pid, path, l, attr, argv, envp) \
    ostep_spawn(pid, path, l, argv, envp)

#endif /* OSTEP_SHIM_H */
