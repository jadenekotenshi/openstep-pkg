/*
 * What SQLite needs on OPENSTEP besides openstep-shim.h and openstep-extra.h.
 * Public domain.
 */
#ifndef OSTEP_SQLITE_H
#define OSTEP_SQLITE_H

#include <sys/param.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/dir.h>
#include <math.h>
#include <pwd.h>

#ifndef UINT64_C
#define INT64_C(c) c##LL
#define UINT64_C(c) c##ULL
#endif
#ifndef S_IFLNK
#define S_IFLNK 0120000
#endif
#ifndef EOVERFLOW
#define EOVERFLOW ERANGE
#endif
#ifndef ETIMEDOUT
#define ETIMEDOUT 60
#endif
#ifndef STDIN_FILENO
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#endif

#undef strdup
#define strdup ostep_strdup
static OSTEP_UNUSED char *
ostep_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = (char *) malloc(n);

    return p == NULL ? NULL : (char *) memcpy(p, s, n);
}

/* Function pointers are taken of these, so they cannot be macros with arguments. */
#undef acosh
#undef asinh
#undef atanh
#define acosh ostep_acosh
#define asinh ostep_asinh
#define atanh ostep_atanh
static OSTEP_UNUSED double
ostep_acosh(double x)
{
    return log(x + sqrt(x * x - 1.0));
}
static OSTEP_UNUSED double
ostep_asinh(double x)
{
    double y = x < 0 ? -x : x;

    y = y < 1e-5 ? y - y * y * y / 6 : log(y + sqrt(y * y + 1.0));
    return x < 0 ? -y : y;
}
static OSTEP_UNUSED double
ostep_atanh(double x)
{
    return (x < 0 ? -x : x) < 1e-5 ? x + x * x * x / 3
        : 0.5 * log((1.0 + x) / (1.0 - x));
}

/* trunc() is needed as a function too. */
#undef trunc
#define trunc ostep_truncate
static OSTEP_UNUSED double
ostep_truncate(double x)
{
    return x < 0 ? ceil(x) : floor(x);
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

/* The shell only wants the full name of a file: links in it can stay. */
#undef realpath
#define realpath ostep_realpath
static OSTEP_UNUSED char *
ostep_realpath(const char *path, char *out)
{
    char dir[MAXPATHLEN];
    struct stat st;

    if (stat(path, &st) == -1)
        return NULL;
    dir[0] = '\0';
    if (path[0] != '/' && getwd(dir) == NULL)
        return NULL;
    if (strlen(dir) + strlen(path) + 2 > MAXPATHLEN) {
        errno = ENAMETOOLONG;
        return NULL;
    }
    if (out == NULL && (out = (char *) malloc(MAXPATHLEN)) == NULL)
        return NULL;
    if (dir[0] != '\0')
        sprintf(out, "%s/%s", dir, path);
    else
        strcpy(out, path);
    return out;
}

#endif
