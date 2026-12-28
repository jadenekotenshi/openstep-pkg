#!/usr/local/bin/ksh
# Not part of the package: find out where perl crashes when the libtool test runs
# autoreconf.  Usage, from the top of the tree: /usr/local/bin/ksh libtool/trace.sh
# Runs "pkg test libtool" with autom4te watched; if nothing crashes, runs autoreconf by
# itself with environments of different sizes.  Stops at the first crash.
# Writes /tmp/lt.trace.  Changes nothing outside /tmp.
PERL=${PERL-/usr/local/bin/perl}
AT=${AT-/usr/local/bin/autom4te}
GDB=${GDB-/bin/gdb}
KSH=${KSH-/usr/local/bin/ksh}
PATH=${LTPATH-/usr/local/bin:/usr/ucb:/bin:/usr/bin}
PKGTEST=${PKGTEST-"./pkg test libtool"}
TOP=`pwd`
OUT=/tmp/lt.trace
W=/tmp/lt-trace-$$
SHELL=/bin/sh
export PATH PERL AT GDB OUT W SHELL
mkdir $W $W/p $W/p/m4 || exit 1
cd $W/p || exit 1

cat > configure.ac <<'E'
AC_INIT([pkgtest], [1.5])
AC_CONFIG_SRCDIR([main.c])
AC_CONFIG_AUX_DIR([build-aux])
AC_CONFIG_MACRO_DIRS([m4])
AM_INIT_AUTOMAKE([foreign])
AC_PROG_CC
AM_PROG_AR
LT_INIT([disable-shared])
AC_CONFIG_FILES([Makefile])
AC_OUTPUT
E
cat > Makefile.am <<'E'
ACLOCAL_AMFLAGS = -I m4
lib_LTLIBRARIES = libtwice.la
libtwice_la_SOURCES = twice.c
bin_PROGRAMS = prog
prog_SOURCES = main.c
prog_LDADD = libtwice.la
E
echo 'int twice(int n) { return n * 2; }' > twice.c
echo 'int main(void) { return 0; }' > main.c

# Stands in for autom4te: runs it, and if it is killed by a signal runs the very same
# command again, twice as it is and then in gdb.
{ echo "#!$KSH"; cat <<'E'; } > $W/autom4te
in=/dev/null
for a in "$@"; do
    [ "x$a" = x- ] && in=$W/stdin
done
[ $in = /dev/null ] || cat > $in
rm -rf $W/before
[ -d autom4te.cache ] && cp -r autom4te.cache $W/before
"$AT" "$@" < $in
rc=$?
echo "autom4te: $rc, environment `env | wc -c` bytes, arguments `print -r -- "$*" | wc -c`" >> $OUT
[ $rc -lt 128 ] && exit $rc
again() {
    rm -rf autom4te.cache
    [ -d $W/before ] && cp -r $W/before autom4te.cache
}
{
    echo "== autom4te ended with $rc; arguments: $#"
    for i in 1 2; do
        again
        "$AT" "$@" < $in > $W/again.out 2>&1
        echo "again: $?, output `wc -c < $W/again.out` bytes"
    done
    {
        echo "set height 0"
        echo "set width 0"
        print -rn -- "run $AT"
        for a in "$@"; do
            print -rn -- " '`print -r -- "$a" | sed "s/'/'\\\\\\\\''/g"`'"
        done
        echo " < $in > $W/gdb.out"
        echo "bt 25"
        echo "x/6i \$pc"
        echo "info registers"
        echo "echo == outermost frames\\n"
        echo "bt -6"
    } > $W/gdb.cmd
    again
    echo "== gdb"
    "$GDB" "$PERL" < $W/gdb.cmd 2>&1
    echo
} >> $OUT
exit $rc
E
chmod +x $W/autom4te

{
    echo "== limits"
    ulimit -a 2>&1
    echo "== perl"
    ls -l "$PERL"
    "$PERL" -V:usemymalloc -V:optimize -V:ccflags
    echo "perl's local revision: `cat /usr/local/var/pkg/db/installed/perl/revision 2>&1`"
} > $OUT 2>&1
AUTOM4TE=$W/autom4te
export AUTOM4TE
crashed() {
    grep '^== gdb' $OUT > /dev/null
}

n=1
while [ $n -le 2 ] && ! crashed; do
    echo "pkg test, run $n of 2"
    echo "== pkg test, run $n" >> $OUT
    (cd "$TOP" && $PKGTEST) > $W/log 2>&1
    rc=$?
    { echo "ended with $rc"; tail -20 $W/log; } >> $OUT 2>&1
    n=`expr $n + 1`
done
LTPAD=
n=1
while [ $n -le 14 ] && ! crashed; do
    echo "autoreconf by itself, run $n of 14"
    echo "== autoreconf, run $n" >> $OUT
    rm -rf autom4te.cache aclocal.m4 configure build-aux m4
    mkdir m4
    LTPAD=$LTPAD`echo $n | sed 's/.*/xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx/;s/.*/&&&&&&/'`
    export LTPAD
    autoreconf -i > $W/log 2>&1
    rc=$?
    echo "ended with $rc" >> $OUT
    [ $rc = 0 ] || tail -8 $W/log >> $OUT
    n=`expr $n + 1`
done
cd /tmp
rm -rf $W
echo "wrote $OUT (`wc -l < $OUT` lines)"
if grep '^== gdb' $OUT > /dev/null; then
    echo "It crashed.  The part that matters most:"
    sed -n '/Program /,/^#9 /p' $OUT | cut -c1-150
else
    echo "It did not crash this time."
fi
