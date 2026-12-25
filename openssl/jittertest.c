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
    printf("%s: n %d, distinct %d, commonest %u x %d, evenly spaced %d\n",
           what, n, distinct, value, common, repeats);
}

int main()
{
    struct timeval last, begin, now, wait;
    unsigned int turns;
    long start;
    int run, n, i, k;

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
