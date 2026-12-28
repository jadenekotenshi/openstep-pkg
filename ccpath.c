/* ccpath - put the compiler's own path back in files built through ccache.
 *
 * With USE_CCACHE=1 pkg has a build call /usr/local/lib/gcc-4.2 (a script of the ccache
 * package) in place of /usr/local/bin/gcc-4.2, and many packages record the compiler they
 * were built with.  Both paths are equally long, so the right one can be written over the
 * other in any file, programs included.  g++-4.2 likewise.
 *
 *     find . -type f -print | ccpath
 *
 * Dates and modes stay as they were (ld refuses a library newer than its table of
 * contents).  Prints how many files it changed.  Status 1 if one could not be done.
 */
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/file.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#ifdef __linux__
#include <unistd.h>
#endif

#define LEN 22			/* strlen("/usr/local/lib/gcc-4.2") */
#define DIR_AT 11		/* where "lib" is in it */

static char buf[LEN - 1 + 16384];

/* Returns 1 if the file was changed, 0 if there was nothing to do, -1 for an error. */
static int fix(char *name)
{
    struct stat st;
    struct timeval tv[2];
    int in, out = -1, keep = 0, n, i, end;
    long base = 0;		/* where in the file buf starts */

    if (stat(name, &st) != 0 || (in = open(name, O_RDONLY, 0)) < 0)
        return -1;
    while ((n = read(in, buf + keep, sizeof(buf) - keep)) > 0) {
        end = keep + n;
        for (i = 0; i + LEN <= end; i++) {
            if (buf[i] != '/' ||
                (memcmp(buf + i, "/usr/local/lib/gcc-4.2", LEN) != 0 &&
                 memcmp(buf + i, "/usr/local/lib/g++-4.2", LEN) != 0))
                continue;
            if (out < 0) {
                chmod(name, (st.st_mode & 07777) | 0600);
                if ((out = open(name, O_WRONLY, 0)) < 0)
                    break;
            }
            if (lseek(out, (off_t) (base + i + DIR_AT), 0) < 0 ||
                write(out, "bin", 3) != 3)
                break;
        }
        if (i + LEN <= end) {	/* left early */
            n = -1;
            break;
        }
        /* A path may go on in the next piece. */
        keep = end < LEN - 1 ? end : LEN - 1;
        memmove(buf, buf + end - keep, keep);
        base += end - keep;
    }
    close(in);
    if (out < 0 && n == 0)
        return 0;
    if (out >= 0 && close(out) != 0)
        n = -1;
    tv[0].tv_sec = st.st_atime;
    tv[1].tv_sec = st.st_mtime;
    tv[0].tv_usec = tv[1].tv_usec = 0;
    if (utimes(name, tv) != 0)
        n = -1;
    if (chmod(name, st.st_mode & 07777) != 0)
        n = -1;
    return n < 0 ? -1 : 1;
}

int main(void)
{
    static char name[4096];
    int changed = 0, status = 0, r;
    char *nl;

    while (fgets(name, sizeof name, stdin) != NULL) {
        if ((nl = strchr(name, '\n')) != NULL)
            *nl = '\0';
        r = fix(name);
        if (r < 0) {
            perror(name);
            status = 1;
        } else
            changed += r;
    }
    printf("%d\n", changed);
    return status;
}
