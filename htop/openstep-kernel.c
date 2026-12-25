/*
 * Processes and system figures for htop on OPENSTEP 4.2.
 *
 * For root: the kernel's process list through /dev/kmem, and Mach's task and
 * thread information, the way top's NEXTSTEP module (Tim Pugh) gets them.
 * Mach gives other processes' tasks to root only, so for anyone else the
 * figures come from ps(1) and uptime(1), which have the privileges they need.
 * Command lines always come from ps(1): the kernel structure that holds them
 * is not documented, and cannot be read on SPARC.
 *
 * Built with the system compiler, so this is C89.  Public domain.
 */
#include <sys/types.h>
#include <sys/param.h>
#include <sys/signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <pwd.h>
#include <nlist.h>
#include <sys/dir.h>
#import <kernserv/lock.h>
#import <kernserv/queue.h>
typedef lock_t lock_data_t;
#include <sys/user.h>
#include <sys/proc.h>
#include <sys/dk.h>
#include <sys/file.h>
#include <sys/time.h>
#import <mach/mach.h>
#import <mach/vm_statistics.h>
#include "openstep-kernel.h"

#define MAXPROCS 4096
#define LSCALE 1000             /* of avenrun */

static struct nlist names[] = {
    { "_avenrun" }, { "_allproc" }, { "_cp_time" }, { "_boottime" }, { 0 }
};
#define N_AVENRUN 0
#define N_ALLPROC 1
#define N_CP_TIME 2
#define N_BOOTTIME 3

static int kmem = -1;
static long total_kb;

/* One line of ps(1), kept from scan to scan. */
struct ps_line {
    int pid, ppid, uid, priority, nice;
    char state;
    double cpu;
    long vsize, rsize;
    unsigned long time;
    char tty[12];
    char *command;
    int known;                  /* the "ps -axl" fields are filled in */
};
static struct ps_line *ps_list;
static int ps_count, ps_alloc;

static struct ok_proc *procs;
static int procs_alloc;

static int
kread(int which, unsigned long where, void *buf, int size)
{
    if (kmem < 0)
        return 0;
    if (which >= 0) {
        if (names[which].n_type == 0 || names[which].n_value == 0)
            return 0;
        where = names[which].n_value;
    }
    if (lseek(kmem, (long) where, L_SET) == -1)
        return 0;
    return read(kmem, (char *) buf, size) == size;
}

void
ok_init(void)
{
    host_basic_info_data_t host;
    unsigned int count = HOST_BASIC_INFO_COUNT;

    kmem = open("/dev/kmem", O_RDONLY, 0);
    if (kmem >= 0) {
        (void) fcntl(kmem, F_SETFD, 1);
        if (nlist("/mach", names) == -1)
            memset(names, 0, sizeof names);
    }
    /* Should someone have made htop setuid or setgid: that was all it is for. */
    (void) setgid(getgid());
    (void) setuid(getuid());
    if (host_info(host_self(), HOST_BASIC_INFO, (host_info_t) &host, &count)
        == KERN_SUCCESS)
        total_kb = (long) ((unsigned long) host.memory_size / 1024);
}

/* Split a line in place; the last field gets the rest of it. */
static int
split(char *line, char **field, int max)
{
    int n = 0;

    for (;;) {
        while (*line == ' ' || *line == '\t')
            line++;
        if (*line == 0)
            return n;
        field[n++] = line;
        if (n == max)
            return n;
        while (*line != 0 && *line != ' ' && *line != '\t')
            line++;
        if (*line != 0)
            *line++ = 0;
    }
}

/* fgets() without the newline, dropping what does not fit. */
static char *
get_line(char *buf, int size, FILE *f)
{
    int n, c;

    if (fgets(buf, size, f) == NULL)
        return NULL;
    n = strlen(buf);
    if (n > 0 && buf[n - 1] != '\n')
        while ((c = getc(f)) != EOF && c != '\n')
            ;
    while (n > 0 && isspace((unsigned char) buf[n - 1]))
        buf[--n] = 0;
    return buf;
}

static int
column(char **field, int n, const char *name)
{
    int i;

    for (i = 0; i < n; i++)
        if (strcmp(field[i], name) == 0)
            return i;
    return -1;
}

/* "1.95M", "344K" or plain kilobytes. */
static long
kilobytes(const char *s)
{
    double v = atof(s);
    int n = strlen(s);

    if (n > 0 && s[n - 1] == 'M')
        v *= 1024;
    else if (n > 0 && s[n - 1] == 'G')
        v *= 1024.0 * 1024;
    return (long) v;
}

/* "3:04", "12:34.5" or "1:02:03", in hundredths; 0 and no *ok if it is not. */
static unsigned long
cpu_time(const char *s, int *ok)
{
    unsigned long part = 0, total = 0;
    int colons = 0, digits = 0;

    *ok = 0;
    for (; *s != 0 && *s != '.'; s++) {
        if (*s == ':') {
            if (digits == 0)
                return 0;
            total = (total + part) * 60;
            part = 0;
            digits = 0;
            colons++;
        } else if (isdigit((unsigned char) *s)) {
            part = part * 10 + (*s - '0');
            digits++;
        } else
            return 0;
    }
    if (colons == 0 || digits == 0)
        return 0;
    total = (total + part) * 100;
    if (*s == '.' && isdigit((unsigned char) s[1])) {
        total += (s[1] - '0') * 10;
        if (isdigit((unsigned char) s[2]))
            total += s[2] - '0';
    }
    *ok = 1;
    return total;
}

static int
number(const char *s, int *value)
{
    char *end;
    long v = strtol(s, &end, 10);

    if (end == s || *end != 0)
        return 0;
    *value = (int) v;
    return 1;
}

static struct ps_line *
ps_find(int pid)
{
    int i;

    for (i = 0; i < ps_count; i++)
        if (ps_list[i].pid == pid)
            return &ps_list[i];
    return NULL;
}

static int
user_id(const char *name)
{
    static char last[32];
    static int last_uid;
    struct passwd *pw;
    int uid;

    if (last[0] != 0 && strcmp(name, last) == 0)
        return last_uid;
    if ((pw = getpwnam(name)) != NULL)
        uid = pw->pw_uid;
    else if (!number(name, &uid))
        uid = -2;
    strncpy(last, name, sizeof last - 1);
    last_uid = uid;
    return uid;
}

/*
 * Read "ps -auxww".  The columns are found by their headings.  STAT may hold
 * blanks ("R <"), so the first time after it ends it, and the command follows.
 */
static void
read_ps(void)
{
    FILE *f = popen("/bin/ps -auxww 2>/dev/null", "r");
    struct ps_line *old = ps_list, *p, *q;
    int old_count = ps_count;
    char line[1024], copy[1024], *field[32], *s;
    int n, i, pid, ok, user = -1, c_pid = -1, cpu = -1, vsize = -1, rsize = -1;
    int tty = -1, stat = -1;
    unsigned long t;

    if (f == NULL)
        return;
    ps_list = NULL;
    ps_count = ps_alloc = 0;
    while (get_line(line, sizeof line, f) != NULL) {
        strcpy(copy, line);
        n = split(copy, field, 32);
        if (c_pid < 0) {
            c_pid = column(field, n, "PID");
            user = column(field, n, "USER");
            cpu = column(field, n, "%CPU");
            vsize = column(field, n, "VSIZE");
            if (vsize < 0)
                vsize = column(field, n, "SZ");
            rsize = column(field, n, "RSIZE");
            if (rsize < 0)
                rsize = column(field, n, "RSS");
            tty = column(field, n, "TT");
            stat = column(field, n, "STAT");
            if (stat < 0)
                break;
            continue;
        }
        /* Mach tasks without a Unix process have pid -1. */
        if (n <= stat || !number(field[c_pid], &pid) || pid < 0)
            continue;
        t = 0;
        ok = 0;
        for (i = stat + 1; i < n && !ok; i++)
            t = cpu_time(field[i], &ok);
        if (ps_count == ps_alloc) {
            ps_alloc = ps_alloc ? ps_alloc * 2 : 64;
            q = (struct ps_line *) malloc(ps_alloc * sizeof *q);
            if (q == NULL)
                break;
            if (ps_list != NULL) {
                memcpy(q, ps_list, ps_count * sizeof *q);
                free(ps_list);
            }
            ps_list = q;
        }
        p = &ps_list[ps_count];
        memset(p, 0, sizeof *p);
        p->pid = pid;
        p->state = field[stat][0];
        p->time = t;
        if (user >= 0)
            p->uid = user_id(field[user]);
        if (cpu >= 0)
            p->cpu = atof(field[cpu]);
        if (vsize >= 0)
            p->vsize = kilobytes(field[vsize]);
        if (rsize >= 0)
            p->rsize = kilobytes(field[rsize]);
        if (tty >= 0 && field[tty][0] != '?')
            strncpy(p->tty, field[tty], sizeof p->tty - 1);
        /* The command as printed, blanks and all. */
        s = ok && i < n ? line + (field[i] - copy) : "";
        p->command = (char *) malloc(strlen(s) + 1);
        if (p->command == NULL)
            break;
        strcpy(p->command, s);
        ps_count++;
    }
    pclose(f);
    if (ps_count == 0 && old_count != 0) {
        /* ps could not run just now. */
        if (ps_list != NULL)
            free(ps_list);
        ps_list = old;
        ps_count = ps_alloc = old_count;
        return;
    }
    for (i = 0; i < old_count; i++) {
        if ((p = ps_find(old[i].pid)) != NULL && old[i].known) {
            p->ppid = old[i].ppid;
            p->uid = old[i].uid;
            p->priority = old[i].priority;
            p->nice = old[i].nice;
            p->known = 1;
        }
        free(old[i].command);
    }
    if (old != NULL)
        free(old);
}

/* The parent, user id, priority and nice value, from "ps -axl". */
static void
read_ps_long(void)
{
    FILE *f = popen("/bin/ps -axl 2>/dev/null", "r");
    struct ps_line *p;
    char line[1024], *field[32];
    int n, pid, v, c_pid = -1, ppid = -1, uid = -1, pri = -1, nice = -1;

    if (f == NULL)
        return;
    while (get_line(line, sizeof line, f) != NULL) {
        n = split(line, field, 32);
        if (c_pid < 0) {
            c_pid = column(field, n, "PID");
            ppid = column(field, n, "PPID");
            uid = column(field, n, "UID");
            pri = column(field, n, "PRI");
            nice = column(field, n, "NI");
            if (nice < 0)
                nice = column(field, n, "NICE");
            if (c_pid < 0)
                break;
            continue;
        }
        if (n <= c_pid || !number(field[c_pid], &pid)
            || (p = ps_find(pid)) == NULL)
            continue;
        if (ppid >= 0 && ppid < n && number(field[ppid], &v))
            p->ppid = v;
        if (uid >= 0 && uid < n && number(field[uid], &v))
            p->uid = v;
        if (pri >= 0 && pri < n && number(field[pri], &v))
            p->priority = v;
        if (nice >= 0 && nice < n && number(field[nice], &v))
            p->nice = v;
        p->known = 1;
    }
    pclose(f);
    /* Those that ended in between: do not ask again on every scan. */
    for (n = 0; n < ps_count; n++)
        ps_list[n].known = 1;
}

static struct ok_proc *
new_proc(int n)
{
    struct ok_proc *p;

    if (n >= procs_alloc) {
        p = (struct ok_proc *) malloc((procs_alloc + 128) * sizeof *p);
        if (p == NULL)
            return NULL;
        if (procs != NULL) {
            memcpy(p, procs, n * sizeof *p);
            free(procs);
        }
        procs = p;
        procs_alloc += 128;
    }
    memset(&procs[n], 0, sizeof procs[n]);
    procs[n].command = "";
    return &procs[n];
}

/* What Mach knows of a process. */
static void
mach_info(struct ok_proc *p)
{
    task_t task;
    struct task_basic_info ti;
    struct thread_basic_info th;
    thread_array_t list;
    unsigned int count, n, i;
    long sec, usec;
    int first = 1, own = p->pid == getpid();

    if (task_by_unix_pid(task_self(), p->pid, &task) != KERN_SUCCESS)
        return;
    count = TASK_BASIC_INFO_COUNT;
    if (task_info(task, TASK_BASIC_INFO, (task_info_t) &ti, &count)
        == KERN_SUCCESS) {
        p->vsize = (long) ((unsigned long) ti.virtual_size / 1024);
        p->rsize = (long) ((unsigned long) ti.resident_size / 1024);
        /* The threads that have ended. */
        sec = ti.user_time.seconds + ti.system_time.seconds;
        usec = ti.user_time.microseconds + ti.system_time.microseconds;
    } else
        sec = usec = 0;
    if (task_threads(task, &list, &n) == KERN_SUCCESS) {
        p->threads = n;
        for (i = 0; i < n; i++) {
            count = THREAD_BASIC_INFO_COUNT;
            if (thread_info(list[i], THREAD_BASIC_INFO, (thread_info_t) &th,
                            &count) == KERN_SUCCESS
#ifdef TH_FLAGS_IDLE
                && !(th.flags & TH_FLAGS_IDLE)
#endif
                ) {
                sec += th.user_time.seconds + th.system_time.seconds;
                usec += th.user_time.microseconds + th.system_time.microseconds;
                p->cpu += th.cpu_usage * 100.0 / TH_USAGE_SCALE;
                if (first)
                    p->priority = th.cur_priority;
                if (th.run_state == TH_STATE_RUNNING)
                    p->state = 'R';
                else if (first && th.run_state == TH_STATE_UNINTERRUPTIBLE)
                    p->state = 'D';
                else if (first && (th.run_state == TH_STATE_STOPPED
                                   || th.run_state == TH_STATE_HALTED))
                    p->state = 'T';
                first = 0;
            }
            if (!own)
                (void) port_deallocate(task_self(), list[i]);
        }
        (void) vm_deallocate(task_self(), (vm_address_t) list,
                             n * sizeof *list);
    }
    if (!own)
        (void) port_deallocate(task_self(), task);
    p->time = sec * 100 + usec / 10000;
}

/* The kernel's list, for root.  Returns the number of processes, or 0. */
static int
walk_kernel(void)
{
    static int scans, again;
    struct proc *next, kp;
    struct ok_proc *p;
    struct ps_line *ps;
    int n = 0, i, fresh = 0;

    if (geteuid() != 0 || !kread(N_ALLPROC, 0L, &next, sizeof next))
        return 0;
    while (next != NULL && n < MAXPROCS
           && kread(-1, (unsigned long) next, &kp, sizeof kp)) {
        next = kp.p_nxt;
        if (kp.p_stat == 0)
            continue;
        if ((p = new_proc(n)) == NULL)
            break;
        p->pid = kp.p_pid;
        p->uid = kp.p_uid;
#ifdef HAVE_P_PPID
        p->ppid = kp.p_ppid;
#endif
#ifdef HAVE_P_PGRP
        p->pgrp = kp.p_pgrp;
#endif
        p->nice = kp.p_nice - NZERO;
        p->threads = 1;
        p->state = kp.p_stat == SZOMB ? 'Z' : kp.p_stat == SSTOP ? 'T' : 'S';
        if (kp.p_stat != SZOMB)
            mach_info(p);
        if (ps_find(p->pid) == NULL)
            fresh = 1;
        n++;
    }
    /*
     * ps(1) is slow, so run it for new processes, once more on the scan after
     * (they may have been between fork and exec), and now and then.
     */
    if (fresh || again || ++scans >= 20) {
        read_ps();
#ifndef HAVE_P_PPID
        read_ps_long();
#endif
        again = fresh;
        scans = 0;
    }
    for (i = 0; i < n; i++)
        if ((ps = ps_find(procs[i].pid)) != NULL) {
            procs[i].command = ps->command;
            strcpy(procs[i].tty, ps->tty);
#ifndef HAVE_P_PPID
            procs[i].ppid = ps->ppid;
#endif
        }
    return n;
}

int
ok_scan_procs(struct ok_proc **list)
{
    static int scans;
    struct ok_proc *p;
    int n = walk_kernel(), i, unknown = 0;

    if (n == 0) {
        read_ps();
        for (i = 0; i < ps_count; i++)
            if (!ps_list[i].known)
                unknown = 1;
        if (unknown || ++scans >= 10) {
            read_ps_long();
            scans = 0;
        }
        for (i = 0; i < ps_count && (p = new_proc(n)) != NULL; i++, n++) {
            p->pid = ps_list[i].pid;
            p->ppid = ps_list[i].ppid;
            p->uid = ps_list[i].uid;
            p->priority = ps_list[i].priority;
            p->nice = ps_list[i].nice;
            p->threads = 1;
            p->state = ps_list[i].state;
            p->cpu = ps_list[i].cpu;
            p->vsize = ps_list[i].vsize;
            p->rsize = ps_list[i].rsize;
            p->time = ps_list[i].time;
            strcpy(p->tty, ps_list[i].tty);
            p->command = ps_list[i].command;
        }
    }
    *list = procs;
    return n;
}

/*
 * " 3:04pm  up 2 days, 23:11,  3 users,  load average: 0.06, 0.02, 0.00", also
 * with "up 5 mins", "up 1 hr" and "up 2:15".
 */
static void
read_uptime(struct ok_system *sys)
{
    FILE *f = popen("PATH=/usr/ucb:/usr/bin:/bin uptime 2>/dev/null", "r");
    char line[256], *s, *end;
    long v, up = 0;

    if (f == NULL)
        return;
    s = get_line(line, sizeof line, f);
    pclose(f);
    if (s == NULL)
        return;
    if ((s = strstr(line, "load average")) != NULL
        && (s = strchr(s, ':')) != NULL)
        (void) sscanf(s + 1, "%lf, %lf, %lf", &sys->load[0], &sys->load[1],
                      &sys->load[2]);
    if ((s = strstr(line, " up ")) == NULL)
        return;
    for (s += 4;; s++) {
        while (*s == ' ' || *s == ',')
            s++;
        v = strtol(s, &end, 10);
        if (end == s)
            break;
        s = end;
        if (*s == ':') {
            up += v * 3600 + strtol(s + 1, &end, 10) * 60;
            s = end;
        } else {
            while (*s == ' ')
                s++;
            if (*s == 'd')
                up += v * 86400;
            else if (*s == 'h')
                up += v * 3600;
            else if (*s == 'm')
                up += v * 60;
            else if (*s == 's')
                up += v;
            else
                break;          /* "3 users" */
            while (isalpha((unsigned char) *s) || *s == '(' || *s == ')')
                s++;
        }
        if (*s == 0)
            break;
        s--;
    }
    sys->uptime = up;
}

void
ok_scan_system(struct ok_system *sys)
{
    static struct ok_system last;
    static long old_ticks[CPUSTATES];
    static int have_ticks, skip;
    static struct timeval boot;
    vm_statistics_data_t vm;
    struct timeval now;
    long ticks[CPUSTATES], load[3], delta[CPUSTATES], total = 0;
    double sum = 0;
    int i, ask = 0;

    if (kread(N_AVENRUN, 0L, load, sizeof load))
        for (i = 0; i < 3; i++)
            last.load[i] = (double) load[i] / LSCALE;
    else
        ask = 1;
    if (boot.tv_sec == 0 && !kread(N_BOOTTIME, 0L, &boot, sizeof boot))
        boot.tv_sec = 0;
    if (boot.tv_sec != 0) {
        gettimeofday(&now, NULL);
        last.uptime = now.tv_sec - boot.tv_sec;
    } else
        ask = 1;
    if (ask && --skip < 0) {
        read_uptime(&last);
        skip = 4;
    }

    if (kread(N_CP_TIME, 0L, ticks, sizeof ticks)) {
        for (i = 0; i < CPUSTATES; i++) {
            delta[i] = ticks[i] - old_ticks[i];
            old_ticks[i] = ticks[i];
            total += delta[i];
        }
        /* user, nice, system, idle */
        if (have_ticks && total > 0) {
            last.user = delta[0] * 100.0 / total;
            last.nice = delta[1] * 100.0 / total;
            last.system = delta[2] * 100.0 / total;
        }
        have_ticks = 1;
    } else {
        /* All that the processes use; process 0 holds the idle thread. */
        for (i = 0; i < ps_count; i++)
            if (ps_list[i].pid != 0)
                sum += ps_list[i].cpu;
        last.user = sum > 100 ? 100 : sum;
    }

    if (vm_statistics(task_self(), &vm) == KERN_SUCCESS) {
        double page = vm.pagesize / 1024.0;

        last.wired = (long) (vm.wire_count * page);
        last.active = (long) (vm.active_count * page);
        last.inactive = (long) (vm.inactive_count * page);
    }
    last.total = total_kb;
    *sys = last;
}
