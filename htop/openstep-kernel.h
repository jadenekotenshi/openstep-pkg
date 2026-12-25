/*
 * What htop's OPENSTEP backend (the patched unsupported/ directory) gets from
 * openstep-kernel.c, which the system compiler builds without htop's headers.
 * Public domain.
 */
#ifndef OPENSTEP_KERNEL_H
#define OPENSTEP_KERNEL_H

struct ok_proc {
    int pid, ppid, pgrp, uid;
    int priority, nice, threads;
    char state;                 /* R S D T Z */
    double cpu;                 /* percent */
    long vsize, rsize;          /* kilobytes */
    unsigned long time;         /* hundredths of a second */
    char tty[12];
    const char *command;        /* valid until the next scan */
};

struct ok_system {
    double user, nice, system;  /* percent of the time since the last scan */
    long total, wired, active, inactive;        /* kilobytes */
    double load[3];
    long uptime;                /* seconds */
};

void ok_init(void);
void ok_scan_system(struct ok_system *);
int ok_scan_procs(struct ok_proc **);

#endif
