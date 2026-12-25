/*
 * Not part of the package: does a shell get its terminal, the way sshd gives it one?
 *     cc -O -o /tmp/tt openssh/ttytest.c && /tmp/tt
 * "old" is what sshd did from 2026-12-19, "new" since 2026-12-25; "used" is a terminal
 * that still has the process group of an earlier session.
 */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <sys/wait.h>
#ifdef NeXT
#include <libc.h>
#define GETPGRP() getpgrp(0)
#define WAIT(pid, st) wait4(pid, (void *)(st), WNOHANG | WUNTRACED, (void *)0)
#else
#include <stdlib.h>
#include <unistd.h>
#define GETPGRP() getpgrp()
#define setpgrp(p, g) setpgid(p, g)
#define WAIT(pid, st) waitpid(pid, st, WNOHANG | WUNTRACED)
#endif

static int openmaster(name)
char *name;
{
    char *a, *b;
    int fd;

    for (a = "pqrstuvwxyz"; *a; a++)
        for (b = "0123456789abcdef"; *b; b++) {
            sprintf(name, "/dev/pty%c%c", *a, *b);
            fd = open(name, O_RDWR | O_NDELAY, 0);
            if (fd >= 0) {
                name[5] = 't';
                return fd;
            }
        }
    return -1;
}

static void child(name, slave, new, report)
char *name;
int slave, new, report;
{
    int fd, pgrp = getpid(), now = -1, r = 0, ctty;
    char line[200];

    fd = open("/dev/tty", O_RDWR, 0);
    if (fd >= 0) {
        ioctl(fd, TIOCNOTTY, (char *)0);
        close(fd);
    }
    setpgrp(0, pgrp);                   /* openssh's setsid() */
    if (new)
        setpgrp(0, 0);
    fd = open(name, O_RDWR, 0);
    if (fd >= 0)
        close(fd);
    fd = open("/dev/tty", O_WRONLY, 0);
    ctty = fd >= 0;
    if (fd >= 0)
        close(fd);
    sprintf(line, "/dev/tty %s, group after open %d, ", ctty ? "yes" : "NO",
            (int)GETPGRP() == pgrp ? 1 : (int)GETPGRP());
    if (new) {
        signal(SIGTTOU, SIG_IGN);
        setpgrp(0, pgrp);
    }
    errno = 0;
    r = ioctl(slave, TIOCSPGRP, (char *)&pgrp);
    sprintf(line + strlen(line), "TIOCSPGRP %s, ", r < 0 ? "FAILED" : "ok");
    if (r < 0)
        sprintf(line + strlen(line), "(errno %d) ", errno);
    ioctl(slave, TIOCGPGRP, (char *)&now);
    sprintf(line + strlen(line), "tty %s, shell %s",
            now == pgrp ? "right" : "WRONG", (int)GETPGRP() == pgrp ? "right" : "WRONG");
    signal(SIGTTOU, SIG_DFL);
    write(report, line, strlen(line));
    close(report);
    dup2(slave, 0);
    dup2(slave, 1);
    dup2(slave, 2);
    for (fd = 3; fd < 20; fd++)
        close(fd);
    execl("/bin/csh", "csh", "-f", (char *)0);
    _exit(127);
}

static void try(new, used)
int new, used;
{
    char name[32], line[256], buf[512], out[4096];
    int master, slave, pid, p[2], n, i, st, len = 0, stopped = 0, group = 1234;
    static char cmd[] = "echo me''ow\n";
    struct timeval tv;

    master = openmaster(name);
    if (master < 0 || pipe(p) < 0) {
        printf("no pty\n");
        return;
    }
    slave = open(name, O_RDWR, 0);
    if (slave < 0) {
        printf("%s: errno %d\n", name, errno);
        close(master);
        return;
    }
    if (used)
        ioctl(master, TIOCSPGRP, (char *)&group);
    pid = fork();
    if (pid == 0) {
        close(p[0]);
        close(master);
        child(name, slave, new, p[1]);
    }
    close(p[1]);
    close(slave);
    n = read(p[0], line, sizeof(line) - 1);
    line[n > 0 ? n : 0] = 0;
    close(p[0]);
    fcntl(master, F_SETFL, fcntl(master, F_GETFL, 0) | O_NDELAY);
    for (i = 0; i < 40 && !stopped; i++) {
        tv.tv_sec = 0;
        tv.tv_usec = 100000;
        select(0, (void *)0, (void *)0, (void *)0, &tv);
        if (i == 10)
            write(master, cmd, sizeof(cmd) - 1);
        while ((n = read(master, buf, sizeof(buf))) > 0)
            if (len + n < (int)sizeof(out)) {
                memcpy(out + len, buf, n);
                len += n;
            }
        st = 0;
        if (WAIT(pid, &st) == pid)
            stopped = (st & 0377) == 0177 ? 1 : 2;
    }
    out[len] = 0;
    for (i = 0; i + 4 <= len && strncmp(out + i, "meow", 4) != 0; i++)
        ;
    printf("%s, %s tty: %s\n    %s\n", new ? "new" : "old", used ? "used" : "fresh",
           stopped == 1 ? "shell STOPPED" : stopped == 2 ? "shell EXITED" :
           i + 4 <= len ? "shell WORKS" : "shell SILENT", line);
    fflush(stdout);
    kill(pid, SIGKILL);
    kill(pid, SIGCONT);
    close(master);
    for (i = 0; i < 20 && stopped != 2 && WAIT(pid, &st) != pid; i++) {
        tv.tv_sec = 0;
        tv.tv_usec = 100000;
        select(0, (void *)0, (void *)0, (void *)0, &tv);
    }
}

int main()
{
    signal(SIGHUP, SIG_IGN);
    try(0, 0);
    try(0, 1);
    try(1, 0);
    try(1, 1);
    return 0;
}
