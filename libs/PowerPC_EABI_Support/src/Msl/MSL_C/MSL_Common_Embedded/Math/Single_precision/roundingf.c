#include <PowerPC_EABI_Support/Msl/MSL_C/MSL_Common/math.h>

float floorf(float x)
{
	int i   = (int)x;
	float y = (float)i - x;

	if (*(int*)&y == 0 || (*(int*)&x & 0x7f800000) >= 0x4b800000) {
		return x;
	}

	if (*(int*)&x & 0x80000000) {
		return (float)--i;
	}

	return (float)i;
}
