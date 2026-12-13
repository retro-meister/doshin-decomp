#include "PowerPC_EABI_Support/Msl/MSL_C/MSL_Common/math.h"

/**
 * @TODO: Documentation
 */
int __fpclassifyd__Fd(double x)
{
	switch (__HI(x) & 0x7FF00000) {
	case 0x7FF00000:
	{
		if ((__HI(x) & 0x000FFFFF) || (__LO(x) & 0xFFFFFFFF)) {
			return FP_NAN;
		} else {
			return FP_INFINITE;
		}
		break;
	}
	case 0:
	{
		if ((__HI(x) & 0x000FFFFF) || (__LO(x) & 0xFFFFFFFF)) {
			return FP_SUBNORMAL;
		} else {
			return FP_ZERO;
		}
		break;
	}
	}
	return FP_NORMAL;
}
