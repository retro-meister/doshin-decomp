#ifndef KYOJIN_VECTOR_HPP
#define KYOJIN_VECTOR_HPP

#include <dolphin/mtx.h>

class Vector3 : public Vec {
public:
	Vector3() {}
	Vector3(float fx, float fy, float fz)
	{
		x = fx;
		y = fy;
		z = fz;
	}
	void set(float, float, float);
	void scale(float s) { PSVECScale(this, this, s); }
	void operator+=(Vector3& v) { PSVECAdd(this, &v, this); }
	void operator-=(Vector3& v) { PSVECSubtract(this, &v, this); }
	void normalize() { PSVECNormalize(this, this); }
};

#endif
