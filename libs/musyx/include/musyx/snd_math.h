#ifndef _MUSYX_SND_MATH_H
#define _MUSYX_SND_MATH_H

#include <math.h>

#ifndef TARGET_PC
#ifdef __cplusplus
extern "C" {
#endif

float floorf(float x);

#ifdef __cplusplus
}
#endif
#endif

static inline float salSqrt(float x) {
#ifdef TARGET_PC
  return sqrtf(x);
#else
  volatile float rounded;
  if (x > 0.0f) {
    double estimate = __frsqrte(x);
    estimate = 0.5 * estimate * (3.0 - estimate * estimate * x);
    estimate = 0.5 * estimate * (3.0 - estimate * estimate * x);
    estimate = 0.5 * estimate * (3.0 - estimate * estimate * x);

    rounded = (float)(x * estimate);
    return rounded;
  }

  return x;
#endif
}

static inline float salFmod(float x, float y) {
  if (fabsf(y) > fabsf(x)) {
    return x;
  }

  return x - (long long)(x / y) * y;
}

#endif
