/*
 * What ccache needs on OPENSTEP besides openstep-shim.h.  Public domain.
 */
#ifndef OSTEP_CCACHE_H
#define OSTEP_CCACHE_H

#include <sys/param.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/dir.h>
#include <math.h>
#include <pwd.h>

#ifndef STDIN_FILENO
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#endif
#ifndef INFINITY
#define INFINITY __builtin_inf()
#endif
#ifndef NAN
#define NAN __builtin_nan("")
#endif
#ifndef INTMAX_MAX
#define intmax_t long long
#define uintmax_t unsigned long long
#define INTMAX_MAX INT64_MAX
#define UINTMAX_MAX UINT64_MAX
#endif
#ifndef LLONG_MAX
#define LLONG_MAX 9223372036854775807LL
#define LLONG_MIN (-LLONG_MAX - 1LL)
#define ULLONG_MAX 18446744073709551615ULL
#endif

/* Signal masks: the library has only the 4.3BSD calls. */
#undef sigset_t
#undef sigemptyset
#undef sigaddset
#undef sigprocmask
#undef sigaction
#undef sa_handler
#undef SA_RESTART
#undef SIG_BLOCK
#undef SIG_UNBLOCK
#undef SIG_SETMASK
#define SIG_BLOCK 1
#define SIG_UNBLOCK 2
#define SIG_SETMASK 3
typedef unsigned int ostep_sigset_t;
int sigblock(int);
int sigsetmask(int);

static OSTEP_UNUSED int
ostep_sigprocmask(int how, const ostep_sigset_t *set, ostep_sigset_t *old)
{
    int was = sigblock(0);

    if (old != NULL)
        *old = (ostep_sigset_t) was;
    if (set != NULL) {
        if (how == SIG_BLOCK)
            sigsetmask(was | (int) *set);
        else if (how == SIG_UNBLOCK)
            sigsetmask(was & ~(int) *set);
        else
            sigsetmask((int) *set);
    }
    return 0;
}

#define sigset_t ostep_sigset_t
#define sigemptyset(s) (*(s) = 0, 0)
#define sigaddset(s, n) (*(s) |= 1U << ((n) - 1), 0)
#define sigprocmask ostep_sigprocmask

struct ostep_sigact {
    void (*sa_handler)(int);
    ostep_sigset_t sa_mask;
    int sa_flags;
};
static OSTEP_UNUSED int
ostep_sigact(int sig, const struct ostep_sigact *act, void *old)
{
    (void) old;
    return signal(sig, act->sa_handler) == SIG_ERR ? -1 : 0;
}
#define sigaction ostep_sigact

#undef strdup
#define strdup ostep_strdup
static OSTEP_UNUSED char *
ostep_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = (char *) malloc(n);

    return p == NULL ? NULL : (char *) memcpy(p, s, n);
}

#undef unsetenv
#define unsetenv ostep_unsetenv
extern char **environ;
static OSTEP_UNUSED int
ostep_unsetenv(const char *name)
{
    size_t n = strlen(name);
    char **p, **q;

    for (p = q = environ; *p != NULL; p++)
        if (strncmp(*p, name, n) != 0 || (*p)[n] != '=')
            *q++ = *p;
    *q = NULL;
    return 0;
}

/* From the htop package.  ccache's own stand-in fails on anything but a link. */
#undef realpath
#define realpath ostep_realpath
static OSTEP_UNUSED char *
ostep_realpath(const char *path, char *out)
{
    char rest[MAXPATHLEN], link[MAXPATHLEN], tmp[MAXPATHLEN], *p, *end;
    struct stat st;
    int links = 0, len;
    size_t have;

    if (path == NULL || *path == 0) {
        errno = ENOENT;
        return NULL;
    }
    if (strlen(path) >= sizeof rest) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    strcpy(rest, path);
    if (*path == '/')
        strcpy(out, "/");
    else if (getcwd(out, MAXPATHLEN) == NULL)
        return NULL;
    p = rest;
    for (;;) {
        while (*p == '/')
            p++;
        if (*p == 0)
            return stat(out, &st) < 0 ? NULL : out;
        for (end = p; *end != 0 && *end != '/'; end++)
            ;
        have = strlen(out);
        if (end - p == 1 && *p == '.') {
            p = end;
            continue;
        }
        if (end - p == 2 && p[0] == '.' && p[1] == '.') {
            char *slash = strrchr(out, '/');
            if (slash == out)
                slash++;
            *slash = 0;
            p = end;
            continue;
        }
        if (have + (end - p) + 2 > MAXPATHLEN) {
            errno = ENAMETOOLONG;
            return NULL;
        }
        if (out[have - 1] != '/')
            out[have++] = '/';
        memcpy(out + have, p, end - p);
        out[have + (end - p)] = 0;
        if (lstat(out, &st) < 0)
            return NULL;
        if ((st.st_mode & S_IFMT) != S_IFLNK) {
            p = end;
            continue;
        }
        if (++links > 20) {
            errno = ELOOP;
            return NULL;
        }
        if ((len = readlink(out, link, sizeof link - 1)) < 0)
            return NULL;
        link[len] = 0;
        if (len + strlen(end) >= sizeof tmp) {
            errno = ENAMETOOLONG;
            return NULL;
        }
        strcpy(tmp, link);
        strcat(tmp, end);
        strcpy(rest, tmp);
        p = rest;
        if (link[0] == '/')
            strcpy(out, "/");
        else if (have == 1)
            out[1] = 0;
        else
            out[have - 1] = 0;
    }
}

#undef putenv
#define putenv ostep_putenv
static OSTEP_UNUSED int
ostep_putenv(char *s)
{
    char *eq = strchr(s, '='), *name;
    int rc;

    if (eq == NULL)
        return ostep_unsetenv(s);
    if ((name = ostep_strdup(s)) == NULL)
        return -1;
    name[eq - s] = '\0';
    rc = setenv(name, eq + 1, 1);
    free(name);
    return rc;
}

#undef round
#define round ostep_round
static OSTEP_UNUSED double
ostep_round(double x)
{
    return x < 0 ? -floor(0.5 - x) : floor(x + 0.5);
}

/* utime() on utimes(). */
#define utimbuf ostep_utimbuf
#define utime ostep_utime
struct ostep_utimbuf {
    time_t actime;
    time_t modtime;
};
static OSTEP_UNUSED int
ostep_utime(const char *path, const struct ostep_utimbuf *t)
{
    struct timeval tv[2];

    if (t == NULL) {
        gettimeofday(&tv[0], NULL);
        tv[1] = tv[0];
    } else {
        tv[0].tv_sec = t->actime;
        tv[1].tv_sec = t->modtime;
        tv[0].tv_usec = tv[1].tv_usec = 0;
    }
    return utimes((char *) path, tv);
}

#undef strcasecmp
#undef strncasecmp
#define strcasecmp ostep_strcasecmp
#define strncasecmp ostep_strncasecmp
static OSTEP_UNUSED int
ostep_strncasecmp(const char *a, const char *b, size_t n)
{
    int x, y;

    for (; n > 0; n--, a++, b++) {
        x = tolower((unsigned char) *a);
        y = tolower((unsigned char) *b);
        if (x != y || x == 0)
            return x - y;
    }
    return 0;
}
static OSTEP_UNUSED int
ostep_strcasecmp(const char *a, const char *b)
{
    return ostep_strncasecmp(a, b, (size_t) -1);
}

#endif
