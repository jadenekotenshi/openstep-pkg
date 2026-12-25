/* See openstep-tmux.h.  Public domain. */
#undef sigaction
#include <netdb.h>
#undef localtime_r
#undef gmtime_r
#undef ctime_r

int
ot_sigprocmask(int how, const ot_sigset_t *set, ot_sigset_t *old)
{
    int was;

    if (set == NULL)
        was = sigblock(0);
    else if (how == SIG_BLOCK)
        was = sigblock((int) *set);
    else if (how == SIG_UNBLOCK) {
        was = sigblock(0);
        sigsetmask(was & ~(int) *set);
    } else
        was = sigsetmask((int) *set);
    if (old != NULL)
        *old = (ot_sigset_t) was;
    return 0;
}

int
ot_sigaction(int sig, const struct ot_sigaction *act, struct ot_sigaction *old)
{
    struct sigvec v, was;

    memset(&v, 0, sizeof v);
    memset(&was, 0, sizeof was);
    if (act != NULL) {
        v.sv_handler = act->sa_handler;
        v.sv_mask = (int) act->sa_mask;
        v.sv_flags = act->sa_flags & SA_RESTART ? 0 : SV_INTERRUPT;
    }
    if (sigvec(sig, act != NULL ? &v : NULL, &was) < 0)
        return -1;
    if (old != NULL) {
        old->sa_handler = was.sv_handler;
        old->sa_mask = (ot_sigset_t) was.sv_mask;
        old->sa_flags = was.sv_flags & SV_INTERRUPT ? 0 : SA_RESTART;
    }
    return 0;
}

int
ot_setpgid(pid_t pid, pid_t group)
{
    if (pid == 0)
        pid = getpid();
    return setpgrp(pid, group != 0 ? group : pid);
}

/* 4.3BSD has no sessions: leave the terminal and the process group. */
pid_t
ot_setsid(void)
{
    int fd;

    if ((fd = open("/dev/tty", O_RDWR, 0)) >= 0) {
        ioctl(fd, TIOCNOTTY, 0);
        close(fd);
    }
    setpgrp(0, getpid());
    return getpid();
}

pid_t
ot_tcgetpgrp(int fd)
{
    int group;

    return ioctl(fd, TIOCGPGRP, &group) < 0 ? -1 : group;
}

#if defined(NeXT) && !defined(OSTEP_RIG)
/* A new BSD pty starts without echo or CR to NL conversion. */
static int
pty_defaults(int fd)
{
    static struct tchars chars = { 3, 28, 17, 19, 4, -1 };
    static struct ltchars local = { 26, 25, 18, 15, 23, 22 };
    struct sgttyb mode;

    if (ioctl(fd, TIOCGETP, &mode) < 0)
        return -1;
    mode.sg_ispeed = mode.sg_ospeed = 13;       /* 9600 */
    mode.sg_erase = 0177;
    mode.sg_kill = 21;
    mode.sg_flags = 010 | 020;                  /* ECHO and CRMOD */
    if (ioctl(fd, TIOCSETN, &mode) < 0 || ioctl(fd, TIOCSETC, &chars) < 0 ||
        ioctl(fd, TIOCSLTC, &local) < 0)
        return -1;
    return 0;
}

/* Open a free pair; the name of the terminal's side goes into name. */
static int
pty_master(char *name)
{
    static const char range0[] = "pqrstuvwxyzPQRST", range1[] = "0123456789abcdef";
    const char *a, *b;
    int fd;

    for (a = range0; *a != 0; a++) {
        for (b = range1; *b != 0; b++) {
            sprintf(name, "/dev/pty%c%c", *a, *b);
            if ((fd = open(name, O_RDWR, 0)) < 0) {
                if (errno == ENOENT)
                    break;
                continue;
            }
            name[5] = 't';
            if (access(name, R_OK | W_OK) == 0)
                return fd;
            close(fd);
        }
    }
    errno = ENOENT;
    return -1;
}
#else
#define pty_defaults(fd) 0
extern char *ptsname(int);
extern int grantpt(int), unlockpt(int);
static int
pty_master(char *name)
{
    int fd = open("/dev/ptmx", O_RDWR | O_NOCTTY);

    if (fd < 0 || grantpt(fd) < 0 || unlockpt(fd) < 0)
        return -1;
    strcpy(name, ptsname(fd));
    return fd;
}
#endif

pid_t
ot_forkpty(int *master, char *name, struct termios *tio, struct winsize *ws)
{
    char path[64];
    int fd, slave, pid, mode_ok;

    if ((fd = pty_master(path)) < 0)
        return -1;
    /* Only root can give it away; anyone can already use it otherwise. */
    chown(path, getuid(), (gid_t) -1);
    chmod(path, 0600);
    if (name != NULL)
        strcpy(name, path);

    switch (pid = fork()) {
    case -1:
        close(fd);
        return -1;
    case 0:
        break;
    default:
        *master = fd;
        return pid;
    }

    close(fd);
#if defined(NeXT) && !defined(OSTEP_RIG)
    /* With no terminal and no group, the open makes this terminal ours. */
    ot_setsid();
    setpgrp(0, 0);
    if ((slave = open(path, O_RDWR, 0)) < 0)
        _exit(1);
    /* A shell that does job control wants to be in the foreground. */
    pid = getpid();
    setpgrp(0, pid);
    ioctl(slave, TIOCSPGRP, &pid);
#else
    {
        extern int rig_setsid(void);
        rig_setsid();
    }
    if ((slave = open(path, O_RDWR, 0)) < 0)
        _exit(1);
#endif
    mode_ok = pty_defaults(slave) == 0 &&
        (tio == NULL || tcsetattr(slave, TCSAFLUSH, tio) == 0) &&
        (ws == NULL || ioctl(slave, TIOCSWINSZ, ws) == 0);
    if (!mode_ok)
        _exit(1);
    dup2(slave, 0);
    dup2(slave, 1);
    dup2(slave, 2);
    if (slave > 2)
        close(slave);
    return 0;
}

#ifndef OSTEP_RIG
#define NEXT_MSGHDR struct msghdr
#define NEXT_SENDMSG sendmsg
#define NEXT_RECVMSG recvmsg
#endif

ssize_t
ot_sendmsg_fd(int s, struct iovec *iov, int n, int fd)
{
    NEXT_MSGHDR msg;

    memset(&msg, 0, sizeof msg);
    msg.msg_iov = iov;
    msg.msg_iovlen = n;
    if (fd >= 0) {
        msg.msg_accrights = (caddr_t) &fd;
        msg.msg_accrightslen = sizeof fd;
    }
    return NEXT_SENDMSG(s, &msg, 0);
}

ssize_t
ot_recvmsg_fd(int s, struct iovec *iov, int n, int *fd)
{
    NEXT_MSGHDR msg;
    int got = -1;
    ssize_t len;

    memset(&msg, 0, sizeof msg);
    msg.msg_iov = iov;
    msg.msg_iovlen = n;
    msg.msg_accrights = (caddr_t) &got;
    msg.msg_accrightslen = sizeof got;
    len = NEXT_RECVMSG(s, &msg, 0);
    *fd = len >= 0 && msg.msg_accrightslen == sizeof got ? got : -1;
    return len;
}

/* Resolve every symbolic link; the path must exist. */
char *
ot_realpath(const char *path, char *out)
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
ot_basename(char *path)
{
    char *p;

    if (path == NULL || *path == 0)
        return ".";
    for (p = path + strlen(path) - 1; p > path && *p == '/'; p--)
        *p = 0;
    p = strrchr(path, '/');
    return p != NULL && p[1] != 0 ? p + 1 : path;
}

char *
ot_dirname(char *path)
{
    char *p;

    if (path == NULL || *path == 0)
        return ".";
    for (p = path + strlen(path) - 1; p > path && *p == '/'; p--)
        *p = 0;
    if ((p = strrchr(path, '/')) == NULL)
        return ".";
    while (p > path && *p == '/')
        *p-- = 0;
    if (p == path && *p == '/')
        p[1] = 0;
    return path;
}

struct tm *
ot_localtime_r(const time_t *t, struct tm *out)
{
    struct tm *tm = localtime(t);

    if (tm == NULL)
        return NULL;
    *out = *tm;
    return out;
}

struct tm *
ot_gmtime_r(const time_t *t, struct tm *out)
{
    struct tm *tm = gmtime(t);

    if (tm == NULL)
        return NULL;
    *out = *tm;
    return out;
}

char *
ot_ctime_r(const time_t *t, char *out)
{
    return strcpy(out, ctime(t));
}

int
ot_usleep(unsigned int us)
{
    struct timeval tv;

    tv.tv_sec = us / 1000000;
    tv.tv_usec = us % 1000000;
    return select(0, NULL, NULL, NULL, &tv);
}

int
ot_unsetenv(const char *name)
{
    extern char **environ;
    size_t len = strlen(name);
    char **from, **to;

    for (from = to = environ; from != NULL && *from != NULL; from++)
        if (strncmp(*from, name, len) != 0 || (*from)[len] != '=')
            *to++ = *from;
    if (to != NULL)
        *to = NULL;
    return 0;
}

unsigned int
ot_if_nametoindex(const char *name)
{
    (void) name;
    return 0;
}

char *
ot_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);

    return copy == NULL ? NULL : memcpy(copy, s, n);
}
