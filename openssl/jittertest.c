/*
 * Why does OpenSSL say its random generator is not seeded?  This runs the
 * clock jitter sampling of rand_unix.c (see openssl-1.1.1w-openstep.patch) and
 * prints what its check sees.  It prints no secrets: OpenSSL takes new samples.
 *
 *     cc -O -o /tmp/jt jittertest.c && /tmp/jt
 */
#include <sys/types.h>
#include <sys/time.h>
#include <stdio.h>

#define NEXT_SAMPLES 1024
#define NEXT_BATCHES 64

/* The number of turns of a loop until the clock changes. */
static unsigned int next_jitter_sample(struct timeval *last)
{
    static volatile unsigned char memory[4096];
    struct timeval now;
    unsigned int turns = 0;

    do {
        memory[(turns * 67) & 4095] += (unsigned char)turns;
        turns++;
        gettimeofday(&now, NULL);
    } while (now.tv_usec == last->tv_usec && now.tv_sec == last->tv_sec);
    /* With a fine clock the size of the step varies, not the count. */
    turns += (unsigned int)(now.tv_usec - last->tv_usec) * 257;
    *last = now;
    return turns;
}

/* How often the commonest value occurs; n + 1 if the steps are regular. */
static int next_jitter_common(const unsigned int *sample, int n)
{
    int i, j, same, common = 0, repeats = 0;

    for (i = 0; i < n; i++) {
        same = 0;
        for (j = 0; j < n; j++)
            if (sample[j] == sample[i])
                same++;
        if (same > common)
            common = same;
        if (i >= 2 && sample[i] - sample[i - 1] == sample[i - 1] - sample[i - 2])
            repeats++;
    }
    return repeats > n / 2 ? n + 1 : common;
}

/*
 * How many samples could be guessed from those before them: look back for the
 * last time that the same few values came in a row, and guess what followed.
 * A clock that is read at regular intervals gives such a pattern, although no
 * single value need be common.
 */
static int next_jitter_guessed(const unsigned int *sample, int n)
{
    int context, i, j, k, hits, best = 0;

    for (context = 1; context <= 16; context *= 2) {
        hits = 0;
        for (i = context; i < n; i++) {
            for (j = i - 1; j >= context; j--) {
                for (k = 1; k <= context && sample[j - k] == sample[i - k]; k++)
                    ;
                if (k > context) {
                    hits += sample[j] == sample[i];
                    break;
                }
            }
        }
        if (hits > best)
            best = hits;
    }
    return best;
}

/*
 * The bits that n samples are good for, by how common the commonest value is,
 * or how many can be guessed: always less than log2(n / common) for each.
 * None if the steps are regular.
 */
static int next_jitter_credit(const unsigned int *sample, int n)
{
    int common = next_jitter_common(sample, n);
    int guessed = common > n / 16 ? next_jitter_guessed(sample, n) : 0;

    if (guessed > common)
        common = guessed;
    if (common <= n / 2)
        return n;
    if (common <= n / 4 * 3)
        return n / 4;
    if (common <= n / 8 * 7)
        return n / 8;
    return 0;
}

/* The time from one clock reading to the next, unless the clock was set. */
static long next_jitter_step(const struct timeval *from, const struct timeval *to)
{
    long sec = (long)to->tv_sec - (long)from->tv_sec;
    long usec;

    if (sec < 0 || sec > 1)
        return 0;
    usec = sec * 1000000L + (long)to->tv_usec - (long)from->tv_usec;
    return usec < 0 || usec >= 1000000L ? 0 : usec;
}

static int next_jitter_seed(void)
{
    static unsigned int sample[NEXT_SAMPLES];
    struct timeval last, before, pause;
    long elapsed = 0;
    int n, batch, credit = 0, loops;

    gettimeofday(&last, NULL);
    for (batch = 0; batch < NEXT_BATCHES && credit < NEXT_SAMPLES
                    && elapsed <= 3000000L; batch++) {
        /* What the arithmetic between batches took is no sample. */
        before = last;
        gettimeofday(&last, NULL);
        (void)next_jitter_sample(&last);
        elapsed += next_jitter_step(&before, &last);
        for (n = 0; n < NEXT_SAMPLES; n++) {
            if (n == 128 && elapsed > 1000000L
                && next_jitter_common(sample, n) <= n / 16) {
                credit += n;    /* and as much again below */
                break;
            }
            if (n >= 256 && elapsed > 3000000L)
                break;
            before = last;
            sample[n] = next_jitter_sample(&last);
            elapsed += next_jitter_step(&before, &last);
        }
        credit += next_jitter_credit(sample, n);
        if (n == 128 || (batch == 7 && credit < 256))
            break;
    }
    loops = credit;
    /* Failing that, how long short sleeps take: some seconds, but uneven. */
    for (batch = 0; batch < 2 && credit < 256; batch++) {
        gettimeofday(&last, NULL);
        for (n = 0; n < 256; n++) {
            before = last;
            pause.tv_sec = 0;
            pause.tv_usec = 1000;
            (void)select(0, NULL, NULL, NULL, &pause);
            gettimeofday(&last, NULL);
            sample[n] = (unsigned int)next_jitter_step(&before, &last);
        }
        credit += next_jitter_credit(sample, n);
    }
    printf("loop %d + sleep %d (256 needed): %s\n", loops, credit - loops,
           credit >= 256 ? "SEEDED" : "REFUSED");
    return credit >= 256;
}

static unsigned int sample[NEXT_SAMPLES];
static long step[NEXT_SAMPLES];

/* The commonest value, and how often three samples in a row are evenly spaced. */
static void show(const char *what, int n)
{
    int i, j, same, common = 0, repeats = 0, distinct = 0, first;
    unsigned int value = 0;

    for (i = 0; i < n; i++) {
        same = 0;
        first = 1;
        for (j = 0; j < n; j++)
            if (sample[j] == sample[i]) {
                same++;
                if (j < i)
                    first = 0;
            }
        distinct += first;
        if (same > common) {
            common = same;
            value = sample[i];
        }
        if (i >= 2 && sample[i] - sample[i - 1] == sample[i - 1] - sample[i - 2])
            repeats++;
    }
    printf("%s: n %d, distinct %d, commonest %u x %d, evenly spaced %d, guessed %d\n",
           what, n, distinct, value, common, repeats,
           next_jitter_guessed(sample, n));
}

int main()
{
    struct timeval last, begin, now, wait;
    unsigned int turns;
    long start;
    int run, n, i, k;

    for (run = 0; run < 5; run++) {
        printf("new check, ");
        (void)next_jitter_seed();
    }
    printf("\nthe check of 2026-12-23:\n");
    for (run = 0; run < 5; run++) {
        gettimeofday(&last, NULL);
        (void)next_jitter_sample(&last);
        begin = last;
        start = (long)last.tv_sec;
        for (n = 0; n < NEXT_SAMPLES; n++) {
            if (n == 128 && (long)last.tv_sec - start > 1
                && next_jitter_common(sample, n) <= n / 16)
                break;
            if (n >= 256 && (long)last.tv_sec - start > 3)
                break;
            now = last;
            sample[n] = next_jitter_sample(&last);
            step[n] = (last.tv_sec - now.tv_sec) * 1000000L
                + last.tv_usec - now.tv_usec;
        }
        printf("run %d: %s, %ld ms\n", run + 1,
               next_jitter_common(sample, n) <= n / 2 ? "SEEDED" : "REFUSED",
               (last.tv_sec - begin.tv_sec) * 1000L
               + (last.tv_usec - begin.tv_usec) / 1000);
        show("  as openssl sees it", n);
        if (run == 0) {
            printf("  turns/clock step (us):");
            for (i = 0; i < 32; i++) {
                turns = sample[i] - (unsigned int)step[i] * 257;
                printf(" %u/%ld", turns, step[i]);
            }
            printf("\n");
        }
        for (i = 0; i < n; i++)
            sample[i] -= (unsigned int)step[i] * 257;
        show("  turns alone", n);
        for (i = 0; i < n; i++)
            sample[i] = (unsigned int)step[i];
        show("  clock steps alone", n);
    }

    /* Two other sources, should the first one be of no use here. */
    gettimeofday(&last, NULL);
    for (n = 0; n < 256; n++) {
        now = last;
        for (k = 0; k < 16; k++)
            (void)next_jitter_sample(&last);
        sample[n] = (last.tv_sec - now.tv_sec) * 1000000L
            + last.tv_usec - now.tv_usec;
        if (last.tv_sec - begin.tv_sec > 40)
            break;
    }
    show("time of 16 clock steps", n);
    gettimeofday(&last, NULL);
    for (n = 0; n < 128; n++) {
        now = last;
        wait.tv_sec = 0;
        wait.tv_usec = 1000;
        (void)select(0, NULL, NULL, NULL, &wait);
        gettimeofday(&last, NULL);
        sample[n] = (last.tv_sec - now.tv_sec) * 1000000L
            + last.tv_usec - now.tv_usec;
    }
    show("time of a short sleep", n);
    printf("  first ones (us):");
    for (i = 0; i < 16; i++)
        printf(" %u", sample[i]);
    printf("\n");
    return 0;
}
