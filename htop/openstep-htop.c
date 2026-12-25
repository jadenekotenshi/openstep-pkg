/* See openstep-htop.h.  Public domain. */
#include <getopt.h>
#undef sigaction
#undef localtime_r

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

struct tm *
ot_localtime_r(const time_t *t, struct tm *out)
{
    struct tm *tm = localtime(t);

    if (tm == NULL)
        return NULL;
    *out = *tm;
    return out;
}

char *
ot_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);

    return copy == NULL ? NULL : memcpy(copy, s, n);
}

char *
ot_strndup(const char *s, size_t max)
{
    size_t n = 0;
    char *copy;

    while (n < max && s[n] != 0)
        n++;
    if ((copy = malloc(n + 1)) == NULL)
        return NULL;
    memcpy(copy, s, n);
    copy[n] = 0;
    return copy;
}

char *
ot_stpcpy(char *to, const char *from)
{
    size_t n = strlen(from);

    memcpy(to, from, n + 1);
    return to + n;
}

int
ot_strncasecmp(const char *a, const char *b, size_t n)
{
    int x, y;

    for (; n > 0; n--, a++, b++) {
        x = tolower((unsigned char) *a);
        y = tolower((unsigned char) *b);
        if (x != y)
            return x < y ? -1 : 1;
        if (x == 0)
            break;
    }
    return 0;
}

char *
ot_strcasestr(const char *s, const char *find)
{
    size_t n = strlen(find);

    for (;; s++) {
        if (ot_strncasecmp(s, find, n) == 0)
            return (char *) s;
        if (*s == 0)
            return NULL;
    }
}

char *
ot_strtok_r(char *s, const char *sep, char **save)
{
    if (s == NULL)
        s = *save;
    s += strspn(s, sep);
    if (*s == 0) {
        *save = s;
        return NULL;
    }
    *save = s + strcspn(s, sep);
    if (**save != 0)
        *(*save)++ = 0;
    return s;
}

int
ot_vasprintf(char **out, const char *fmt, va_list ap)
{
    va_list again;
    int n;

    va_copy(again, ap);
    n = vsnprintf(NULL, 0, fmt, again);
    va_end(again);
    if (n < 0 || (*out = malloc((size_t) n + 1)) == NULL)
        return -1;
    return vsnprintf(*out, (size_t) n + 1, fmt, ap);
}

/* getopt_long(), without reordering: options come first. */
char *ot_optarg;
int ot_optind = 1;

int
ot_getopt_long(int argc, char *const *argv, const char *letters,
               const struct option *longs, int *which)
{
    static const char *next = "";
    const char *arg, *value, *p;
    size_t len;
    int i, found = -1, many = 0;

    optarg = NULL;
    if (*next == 0) {
        if (optind >= argc || (arg = argv[optind])[0] != '-' || arg[1] == 0)
            return -1;
        optind++;
        if (arg[1] != '-') {
            next = arg + 1;
        } else {
            arg += 2;
            if (*arg == 0)
                return -1;
            len = strcspn(arg, "=");
            value = arg[len] == '=' ? arg + len + 1 : NULL;
            for (i = 0; longs[i].name != NULL; i++) {
                if (strncmp(longs[i].name, arg, len) != 0)
                    continue;
                if (longs[i].name[len] == 0) {
                    found = i;
                    many = 1;
                    break;
                }
                found = i;
                many++;
            }
            if (many != 1) {
                fprintf(stderr, "%s: %s option --%s\n", argv[0],
                        many ? "ambiguous" : "unknown", arg);
                return '?';
            }
            if (value != NULL && longs[found].has_arg == no_argument) {
                fprintf(stderr, "%s: option --%s takes no value\n", argv[0],
                        longs[found].name);
                return '?';
            }
            if (value == NULL && longs[found].has_arg == required_argument) {
                if (optind >= argc) {
                    fprintf(stderr, "%s: option --%s needs a value\n", argv[0],
                            longs[found].name);
                    return '?';
                }
                value = argv[optind++];
            }
            optarg = (char *) value;
            if (which != NULL)
                *which = found;
            return longs[found].val;
        }
    }
    p = *next == ':' ? NULL : strchr(letters, *next);
    if (p == NULL) {
        fprintf(stderr, "%s: unknown option -%c\n", argv[0], *next++);
        return '?';
    }
    next++;
    if (p[1] == ':') {
        if (*next != 0)
            optarg = (char *) next;
        else if (p[2] != ':') {
            if (optind >= argc) {
                fprintf(stderr, "%s: option -%c needs a value\n", argv[0], *p);
                return '?';
            }
            optarg = argv[optind++];
        }
        next = "";
    }
    return *p;
}
