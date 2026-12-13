#include "PowerPC_EABI_Support/Msl/MSL_C/MSL_Common/math.h"
extern double __ieee754_pow();

/**
 * @TODO: Documentation
 */
double pow(double __x, double __y)
{
	return (double)__ieee754_pow();
}
