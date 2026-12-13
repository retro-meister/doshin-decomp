#ifndef _MUSYX_SND_MATH_H
#define _MUSYX_SND_MATH_H

#include <math.h>

static inline float salSqrt(float x) {
  volatile float rounded;
  if (x > 0.0f) {
    double estimate = __frsqrte(x);
    estimate = 0.5 * estimate * (3.0 - estimate * estimate * x);
    estimate = 0.5 * estimate * (3.0 - estimate * estimate * x);
    estimate = 0.5 * estimate * (3.0 - estimate * estimate * x);

    /* Round the estimate to single precision before using it. */
    rounded = (float)(x * estimate);
    return rounded;
  }

  return x;
}

static inline float salFmod(float x, float y) {
  if (fabsf(y) > fabsf(x)) {
    return x;
  }

  return x - (long long)(x / y) * y;
}

#endif
