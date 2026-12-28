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
