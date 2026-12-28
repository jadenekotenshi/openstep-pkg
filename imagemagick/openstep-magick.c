/* See openstep-magick.h.  Public domain. */

long openstep_memory_kb(void);		/* openstep-memory.c */

long
ostep_sysconf(int what)
{
    switch (what) {
    case _SC_PAGE_SIZE:
        return getpagesize();
    case _SC_PHYS_PAGES:
        /*
         * ImageMagick keeps pixels in memory up to this, and in a file beyond it.
         * Say half of what there is, as the rest of the system is in there too.
         */
        return openstep_memory_kb() / 2 / (getpagesize() / 1024);
    case _SC_OPEN_MAX:
        return getdtablesize();
    case _SC_CLK_TCK:
        return 60;
    }
    errno = EINVAL;
    return -1;
}

int
ostep_utime(const char *path, const struct ostep_utimbuf *t)
{
    struct timeval tv[2];

    tv[0].tv_sec = t->actime;
    tv[1].tv_sec = t->modtime;
    tv[0].tv_usec = tv[1].tv_usec = 0;
    return utimes((char *) path, tv);
}

char *
ostep_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = (char *) malloc(n);

    return p == NULL ? NULL : (char *) memcpy(p, s, n);
}

#undef lseek
long
ostep_lseek(int fd, long offset, int whence)
{
#ifndef OSTEP_TEST_ON_LINUX
    extern long lseek();
#endif

    return lseek(fd, offset, whence);
}

void
ostep_crash(int sig)
{
    signal(sig, SIG_DFL);
    sigsetmask(0);
    kill(getpid(), sig);
    abort();
}

/* From the ccache package. */
static char *
resolve(const char *path, char *out)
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

char *
ostep_realpath(const char *path, char *out)
{
    char *own = NULL, *res;

    if (out == NULL && (out = own = (char *) malloc(MAXPATHLEN)) == NULL)
        return NULL;
    res = resolve(path, out);
    if (res == NULL && own != NULL)
        free(own);
    return res;
}
