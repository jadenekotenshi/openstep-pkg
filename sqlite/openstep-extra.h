/*
 * The rest of what libtiff and ImageMagick need on OPENSTEP, mostly C99
 * mathematics, read after openstep-shim.h.  Static functions behind macros, like
 * that file; both packages carry identical copies.  Public domain.
 */
#ifndef OSTEP_EXTRA_H
#define OSTEP_EXTRA_H

#include <float.h>
#include <math.h>

/* <inttypes.h> formats that openstep-shim.h leaves out. */
#ifndef PRIu16
#define PRId8 "d"
#define PRIu8 "u"
#define PRIx8 "x"
#define PRIX8 "X"
#define PRId16 "d"
#define PRIu16 "u"
#define PRIx16 "x"
#define PRIX16 "X"
#define PRIi32 "i"
#define PRIX32 "X"
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef M_PI_2
#define M_PI_2 1.57079632679489661923
#endif
#ifndef M_LN2
#define M_LN2 0.69314718055994530942
#endif
#ifndef M_LN10
#define M_LN10 2.30258509299404568402
#endif
#ifndef M_E
#define M_E 2.7182818284590452354
#endif
#ifndef M_SQRT2
#define M_SQRT2 1.41421356237309504880
#endif

#undef NAN
#undef INFINITY
#undef isnan
#undef isinf
#undef isfinite
#define NAN __builtin_nanf("")
#define INFINITY __builtin_inff()
#define isnan(x) __builtin_isnan(x)
#define isinf(x) ostep_isinf(x)
#define isfinite(x) ostep_isfinite(x)

static __attribute__((unused)) int
ostep_isinf(double x)
{
    return x > DBL_MAX ? 1 : x < -DBL_MAX ? -1 : 0;
}

static __attribute__((unused)) int
ostep_isfinite(double x)
{
    return x >= -DBL_MAX && x <= DBL_MAX;
}

static __attribute__((unused)) double
ostep_round(double x)
{
    return x < 0 ? -floor(-x + 0.5) : floor(x + 0.5);
}

static __attribute__((unused)) double
ostep_trunc(double x)
{
    return x < 0 ? -floor(-x) : floor(x);
}

static __attribute__((unused)) double
ostep_log2(double x)
{
    return log(x) / M_LN2;
}

#undef round
#undef trunc
#undef lround
#undef log2
#define round(x) ostep_round(x)
#define trunc(x) ostep_trunc(x)
#define lround(x) ((long) ostep_round(x))
#define log2(x) ostep_log2(x)
#undef floorf
#undef ceilf
#undef sqrtf
#undef fabsf
#undef powf
#define floorf(x) ((float) floor(x))
#define ceilf(x) ((float) ceil(x))
#define sqrtf(x) ((float) sqrt(x))
#define fabsf(x) ((float) fabs(x))
#define powf(x, y) ((float) pow(x, y))

/* gcc has these from 4.3 on. */
#if defined(__GNUC__) && (__GNUC__ < 4 || (__GNUC__ == 4 && __GNUC_MINOR__ < 3))
#define __builtin_bswap32(x) ostep_bswap32(x)
#define __builtin_bswap64(x) ostep_bswap64(x)
static inline unsigned int
ostep_bswap32(unsigned int x)
{
    return x << 24 | (x & 0xff00) << 8 | (x >> 8 & 0xff00) | x >> 24;
}
static inline unsigned long long
ostep_bswap64(unsigned long long x)
{
    return (unsigned long long) ostep_bswap32((unsigned int) x) << 32
        | ostep_bswap32((unsigned int) (x >> 32));
}
#endif

#endif
