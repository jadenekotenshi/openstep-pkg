/*
 * More that the OPENSTEP libc lacks, for programs that also need the network;
 * read after openstep-shim.h.  getaddrinfo() and getnameinfo() are written with
 * the 4.3BSD resolver calls and are IPv4 only, like the system.  All functions
 * are static and reached through macros.  Public domain.
 */
#ifndef OSTEP_EXTRA_H
#define OSTEP_EXTRA_H

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/wait.h>

/* The system's are for a union wait; waitpid() gives an int here. */
#undef WIFSTOPPED
#undef WSTOPSIG
#define WIFSTOPPED(s) (((s) & 0xff) == 0x7f)
#define WSTOPSIG(s) (((s) >> 8) & 0xff)

/* Signal masks: the library has only the 4.3BSD calls. */
#undef sigset_t
#undef sigemptyset
#undef sigaddset
#undef sigprocmask
#undef SIG_BLOCK
#undef SIG_UNBLOCK
#undef SIG_SETMASK
#define SIG_BLOCK 1
#define SIG_UNBLOCK 2
#define SIG_SETMASK 3
typedef unsigned int ostep_sigset_t;

static __attribute__((unused)) int
ostep_sigprocmask(int how, const ostep_sigset_t *set, ostep_sigset_t *old)
{
    int was = sigblock(0);

    if (old != NULL)
        *old = (ostep_sigset_t) was;
    if (set != NULL) {
        if (how == SIG_BLOCK)
            sigsetmask(was | (int) *set);
        else if (how == SIG_UNBLOCK)
            sigsetmask(was & ~(int) *set);
        else
            sigsetmask((int) *set);
    }
    return 0;
}

#define sigset_t ostep_sigset_t
#define sigemptyset(s) (*(s) = 0, 0)
#define sigaddset(s, n) (*(s) |= 1U << ((n) - 1), 0)
#define sigprocmask ostep_sigprocmask

static __attribute__((unused)) int
ostep_unsetenv(const char *name)
{
    size_t len = strlen(name);
    char **from, **to;

    for (from = to = environ; *from != NULL; from++)
        if (strncmp(*from, name, len) != 0 || (*from)[len] != '=')
            *to++ = *from;
    *to = NULL;
    return 0;
}

struct ostep_addrinfo {
    int ai_flags, ai_family, ai_socktype, ai_protocol;
    size_t ai_addrlen;
    struct sockaddr *ai_addr;
    char *ai_canonname;
    struct ostep_addrinfo *ai_next;
};

#undef AI_PASSIVE
#undef AI_CANONNAME
#undef AI_NUMERICHOST
#undef AI_ADDRCONFIG
#undef EAI_NONAME
#undef EAI_AGAIN
#undef EAI_FAIL
#undef EAI_FAMILY
#undef EAI_SERVICE
#undef EAI_MEMORY
#undef EAI_OVERFLOW
#undef NI_NUMERICHOST
#undef NI_NUMERICSERV
#undef NI_NAMEREQD
#undef NI_DGRAM
#undef NI_MAXHOST
#undef NI_MAXSERV
#define AI_PASSIVE 1
#define AI_CANONNAME 2
#define AI_NUMERICHOST 4
#define AI_ADDRCONFIG 0
#define EAI_NONAME 1
#define EAI_AGAIN 2
#define EAI_FAIL 3
#define EAI_FAMILY 4
#define EAI_SERVICE 5
#define EAI_MEMORY 6
#define EAI_OVERFLOW 7
#define NI_NUMERICHOST 1
#define NI_NUMERICSERV 2
#define NI_NAMEREQD 4
#define NI_DGRAM 8
#define NI_MAXHOST 1025
#define NI_MAXSERV 32

static __attribute__((unused)) const char *
ostep_gai_strerror(int code)
{
    switch (code) {
    case 0: return "Success";
    case EAI_NONAME: return "Unknown host";
    case EAI_AGAIN: return "Temporary name lookup failure";
    case EAI_FAIL: return "Name lookup failed";
    case EAI_FAMILY: return "Unsupported address family";
    case EAI_SERVICE: return "Unknown service";
    case EAI_MEMORY: return "Out of memory";
    case EAI_OVERFLOW: return "Name too long";
    }
    return "Unknown resolver error";
}

/* A strict dotted quad; inet_addr() takes other forms and has no error value. */
static __attribute__((unused)) int
ostep_parse_ipv4(const char *s, unsigned char *out)
{
    int i;

    for (i = 0; i < 4; i++) {
        unsigned int v = 0, digits = 0;

        while (*s >= '0' && *s <= '9') {
            v = v * 10 + (*s++ - '0');
            if (++digits > 3 || v > 255)
                return 0;
        }
        if (digits == 0 || *s != (i < 3 ? '.' : '\0'))
            return 0;
        s++;
        out[i] = v;
    }
    return 1;
}

static __attribute__((unused)) void
ostep_freeaddrinfo(struct ostep_addrinfo *ai)
{
    struct ostep_addrinfo *next;

    for (; ai != NULL; ai = next) {
        next = ai->ai_next;
        if (ai->ai_canonname != NULL)
            free(ai->ai_canonname);
        free(ai);		/* ai_addr is part of the same block */
    }
}

static __attribute__((unused)) int
ostep_getaddrinfo(const char *host, const char *serv,
    const struct ostep_addrinfo *hints, struct ostep_addrinfo **res)
{
    struct ostep_addrinfo *first = NULL, **tail = &first, *ai;
    int flags = hints != NULL ? hints->ai_flags : 0;
    int type = hints != NULL && hints->ai_socktype ? hints->ai_socktype : SOCK_STREAM;
    int port = 0, i, n = 1;
    unsigned char one[4];
    const unsigned char *addrs[36];
    unsigned char copies[35][4];
    const char *canon = host;

    *res = NULL;
    if (hints != NULL && hints->ai_family != PF_UNSPEC && hints->ai_family != PF_INET)
        return EAI_FAMILY;
    if (host == NULL && serv == NULL)
        return EAI_NONAME;
    if (serv != NULL && *serv != '\0') {
        char *end;
        long v = strtol((char *) serv, &end, 10);

        if (*end == '\0') {
            if (v < 0 || v > 65535)
                return EAI_SERVICE;
            port = htons((unsigned short) v);
        } else {
            struct servent *se = getservbyname((char *) serv,
                type == SOCK_DGRAM ? "udp" : "tcp");

            if (se == NULL)
                return EAI_SERVICE;
            port = se->s_port;
        }
    }
    addrs[0] = one;
    if (host == NULL) {
        memset(one, 0, 4);
        if (!(flags & AI_PASSIVE)) {
            one[0] = 127;
            one[3] = 1;
        }
    } else if (!ostep_parse_ipv4(host, one)) {
        struct hostent *he;

        if (flags & AI_NUMERICHOST)
            return EAI_NONAME;
        he = gethostbyname((char *) host);
        if (he == NULL)
            return h_errno == TRY_AGAIN ? EAI_AGAIN :
                h_errno == NO_RECOVERY ? EAI_FAIL : EAI_NONAME;
        if (he->h_addrtype != AF_INET || he->h_length != 4)
            return EAI_NONAME;
        for (n = 0; n < 35 && he->h_addr_list[n] != NULL; n++) {
            memcpy(copies[n], he->h_addr_list[n], 4);
            addrs[n] = copies[n];
        }
        if (n == 0)
            return EAI_NONAME;
        canon = he->h_name;
    }
    for (i = 0; i < n; i++) {
        struct sockaddr_in *sin;

        ai = (struct ostep_addrinfo *) malloc(sizeof(*ai) + sizeof(*sin));
        if (ai == NULL) {
            ostep_freeaddrinfo(first);
            return EAI_MEMORY;
        }
        memset(ai, 0, sizeof(*ai) + sizeof(*sin));
        sin = (struct sockaddr_in *) (ai + 1);
        sin->sin_family = AF_INET;
        sin->sin_port = port;
        memcpy(&sin->sin_addr, addrs[i], 4);
        ai->ai_flags = flags;
        ai->ai_family = PF_INET;
        ai->ai_socktype = type;
        ai->ai_protocol = hints != NULL ? hints->ai_protocol : 0;
        ai->ai_addrlen = sizeof(*sin);
        ai->ai_addr = (struct sockaddr *) sin;
        *tail = ai;
        tail = &ai->ai_next;
        if (i == 0 && (flags & AI_CANONNAME) && canon != NULL) {
            ai->ai_canonname = (char *) malloc(strlen(canon) + 1);
            if (ai->ai_canonname == NULL) {
                ostep_freeaddrinfo(first);
                return EAI_MEMORY;
            }
            strcpy(ai->ai_canonname, canon);
        }
    }
    *res = first;
    return 0;
}

static __attribute__((unused)) int
ostep_getnameinfo(const struct sockaddr *sa, size_t salen, char *host,
    size_t hostlen, char *serv, size_t servlen, int flags)
{
    const struct sockaddr_in *sin = (const struct sockaddr_in *) sa;
    char num[16];
    const char *name;

    if (salen < sizeof(*sin) || sin->sin_family != AF_INET)
        return EAI_FAMILY;
    if (host != NULL && hostlen > 0) {
        struct hostent *he = NULL;
        unsigned char b[4];

        memcpy(b, &sin->sin_addr, 4);
        if (!(flags & NI_NUMERICHOST))
            he = gethostbyaddr((char *) b, 4, AF_INET);
        if (he != NULL)
            name = he->h_name;
        else if (flags & NI_NAMEREQD)
            return EAI_NONAME;
        else {
            sprintf(num, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
            name = num;
        }
        if (strlen(name) >= hostlen)
            return EAI_OVERFLOW;
        strcpy(host, name);
    }
    if (serv != NULL && servlen > 0) {
        struct servent *se = NULL;

        if (!(flags & NI_NUMERICSERV))
            se = getservbyport(sin->sin_port, flags & NI_DGRAM ? "udp" : "tcp");
        if (se != NULL)
            name = se->s_name;
        else {
            sprintf(num, "%u", (unsigned int) ntohs(sin->sin_port));
            name = num;
        }
        if (strlen(name) >= servlen)
            return EAI_OVERFLOW;
        strcpy(serv, name);
    }
    return 0;
}

#define unsetenv ostep_unsetenv
#define addrinfo ostep_addrinfo
#define getaddrinfo ostep_getaddrinfo
#define freeaddrinfo ostep_freeaddrinfo
#define getnameinfo ostep_getnameinfo
#define gai_strerror ostep_gai_strerror

#endif
