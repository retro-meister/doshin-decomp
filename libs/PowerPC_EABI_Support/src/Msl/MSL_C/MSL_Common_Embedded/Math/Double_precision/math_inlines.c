#include "PowerPC_EABI_Support/Msl/MSL_C/MSL_Common/float.h"
double __frsqrte(double);

#define NAN      (*(float*)__float_nan)
#define INFINITY (*(float*)__float_huge)

/**
 * @TODO: Documentation
 */
double sqrt(double x)
{
	if (x > 0.0) {
		double guess = __frsqrte(x);                           /* returns an approximation to  */
		guess     = .5 * guess * (3.0 - guess * guess * x); /* now have 8 sig bits          */
		guess     = .5 * guess * (3.0 - guess * guess * x); /* now have 16 sig bits         */
		guess     = .5 * guess * (3.0 - guess * guess * x); /* now have 32 sig bits         */
		guess     = .5 * guess * (3.0 - guess * guess * x); /* now have > 53 sig bits       */
		return x * guess;
	} else if (x == 0.0) {
		return 0;
	} else if (x) {
		return NAN;
	}
	return INFINITY;
}
