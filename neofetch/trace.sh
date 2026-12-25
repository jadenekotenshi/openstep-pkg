#!/bin/sh
# Not part of the package: find out where neofetch stops or loops, without its
# output reaching the terminal.  Usage: sh neofetch/trace.sh [SECONDS]
# Writes /tmp/nf.trace (at most 8000 lines) and prints a summary with no escape codes.
NF=${NF-/usr/local/bin/neofetch}
rm -f /tmp/nf.trace /tmp/nf.pid /tmp/nf.done
(
    sh -c 'echo $$ > /tmp/nf.pid; exec /usr/local/bin/bash "$1" --config none -vv' sh "$NF" \
        < /dev/null 2>&1 | head -8000 > /tmp/nf.trace
    echo done > /tmp/nf.done
) &
n=0
while [ $n -lt ${1-120} ] && [ ! -f /tmp/nf.done ]; do
    sleep 2
    n=`expr $n + 2`
done
if [ -f /tmp/nf.done ]; then
    echo "ended by itself within $n seconds"
else
    echo "STILL RUNNING after $n seconds; stopping it"
    kill `cat /tmp/nf.pid`
    sleep 2
fi
echo "trace lines: `wc -l < /tmp/nf.trace` (8000 means that it was cut off)"
echo "== the last 25 lines, cut to 110 characters"
tail -25 /tmp/nf.trace | cat -v | cut -c1-110
