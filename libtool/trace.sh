#!/usr/local/bin/ksh
# Not part of the package: find out what crashes when "pkg test libtool" runs aclocal.
# Usage, from the top of the tree: /usr/local/bin/ksh libtool/trace.sh
#  1. Runs "pkg test libtool" just as it is, with core dumps on, and has gdb look at the
#     core that a crash leaves in /cores (if that directory exists).
#  2. Starts programs with the command line that aclocal uses and an environment that
#     grows a little each time: directly, through "#!", and through ksh.
# Writes /tmp/lt.trace.  Changes nothing outside /tmp and /cores.
PERL=${PERL-/usr/local/bin/perl}
KSH=${KSH-/usr/local/bin/ksh}
GDB=${GDB-/bin/gdb}
CC=${LTCC-/usr/local/bin/gcc-4.2}
CORES=${CORES-/cores}
PKGTEST=${PKGTEST-"./pkg test libtool"}
OUT=/tmp/lt.trace
W=/tmp/lt-trace-$$
mkdir $W $W/p $W/p/m4 || exit 1
echo "== `date`" > $OUT

echo "1. pkg test libtool, as it is"
touch $W/start
( ulimit -c unlimited; $PKGTEST ) > $W/log 2>&1
rc=$?
{ echo "== pkg test ended with $rc"; grep -i 'error' $W/log; echo "== core files"; } >> $OUT
if [ -d $CORES ]; then
    find $CORES -type f -newer $W/start -print > $W/cores
    cat $W/cores >> $OUT
    for core in `cat $W/cores`; do
        for prog in $PERL $KSH; do
            echo "== gdb $prog $core" >> $OUT
            printf 'set height 0\nbt 15\nx/4i $pc\ninfo registers\n' |
                $GDB $prog $core >> $OUT 2>&1
            echo >> $OUT
        done
    done
else
    echo "there is no $CORES directory" >> $OUT
fi

PATH=${LTPATH-/usr/local/bin:$PATH}
export PATH
cp ${LTTEST-libtool/test} $W/test
cd $W/p || exit 1
# The files that the test makes, up to its autoreconf.
sed -n '/^cat > configure.ac/,/^run autoreconf/p' $W/test | sed '$d' > $W/files.sh
. $W/files.sh
glibtoolize=glibtoolize
type $glibtoolize > /dev/null 2>&1 || glibtoolize=libtoolize
$glibtoolize -i > $W/log 2>&1
aclocal --verbose -I m4 2>&1 | sed -n 's/.*running WARNINGS=none *autom4te //p;s/.*running WARNINGS=none *[^ ]*\/autom4te //p' |
    sed 1q > $W/args
echo "== command line: `wc -c < $W/args` bytes" >> $OUT

cat > $W/sweep.c <<'E'
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern char **environ;		/* fork(), wait() and execve() are left undeclared */

/* sweep NAME LIMIT STEP PROGRAM ARG...: run it with 0, STEP, ... more bytes of environment */
int
main(int argc, char **argv)
{
    int limit = atoi(argv[2]), step = atoi(argv[3]), n, i, pid, got, bad = 0, runs = 0;
    int was = 0, status, kind;
    char **env, *pad = malloc(limit + 100);

    for (n = 0; environ[n]; n++)
	;
    env = (char **)malloc((n + 2) * sizeof(char *));
    for (i = 0; i < n; i++)
	env[i] = environ[i];
    env[n] = pad;
    env[n + 1] = 0;
    for (i = 0; i <= limit; i += step) {
	strcpy(pad, "LTPAD=");
	memset(pad + 6, 'x', i);
	pad[6 + i] = 0;
	fflush(stdout);
	pid = fork();
	if (pid == 0) {
	    execve(argv[4], argv + 4, env);
	    perror(argv[4]);
	    _exit(99);
	}
	status = 0;
	while ((got = wait(&status)) != pid && got > 0)
	    ;
	runs++;
	kind = status & 0xffff;
	if (kind)
	    bad++;
	if (kind != was)
	    printf("  +%d bytes: signal %d, exit status %d\n", i, kind & 127, (kind >> 8) & 255);
	was = kind;
    }
    printf("%s: %d of %d failed\n", argv[1], bad, runs);
    return 0;
}
E
echo 'int main(void) { return 0; }' > $W/nothing.c
echo "#!$PERL
exit 0;" > $W/script
chmod +x $W/script
{ $CC -w $W/sweep.c -o $W/sweep && $CC $W/nothing.c -o $W/nothing; } >> $OUT 2>&1
WARNINGS=none
export WARNINGS
LIMIT=${LIMIT-8400}
STEP=${STEP-28}
echo "2. the kernel, ksh and perl with that command line (this takes a while)"
args=`cat $W/args`
{
    echo "== environment: `env | wc -c` bytes"
    eval "$W/sweep 'a program, directly' $LIMIT $STEP $W/nothing $args" 2>&1
    eval "$W/sweep 'a perl script, directly' $LIMIT $STEP $W/script $args" 2>&1
    $W/sweep "a program, through ksh" $LIMIT $STEP $KSH -c "$W/nothing $args" 2>&1
    $W/sweep "a perl script, through ksh" $LIMIT $STEP $KSH -c "$W/script $args" 2>&1
} | tee -a $OUT
cd /tmp
rm -rf $W
echo "wrote $OUT:"
grep '^== pkg\|rror\|there is no\|^#[0-6] \|^Program\|^== gdb' $OUT | cut -c1-150
