#ifndef KYOJIN_VECTOR_HPP
#define KYOJIN_VECTOR_HPP

#include <dolphin/mtx.h>

#define PI 3.141592653589793

class Vector2 {
public:
	Vector2() {}
	Vector2(float fx, float fy) : x(fx), y(fy) {}

	float x;
	float y;
};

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
	float length() { return PSVECMag(this); }
	float dot(Vector3& v) { return PSVECDotProduct(this, &v); }
	Vector3 operator+(Vector3& v)
	{
		Vector3 r = *this;
		PSVECAdd(&r, &v, &r);
		return r;
	}
	Vector3 operator*(float s)
	{
		Vector3 r = *this;
		PSVECScale(&r, &r, s);
		return r;
	}
	void scale(float s) { PSVECScale(this, this, s); }
	void operator+=(Vector3& v) { PSVECAdd(this, &v, this); }
	void operator-=(Vector3& v) { PSVECSubtract(this, &v, this); }
	void normalize() { PSVECNormalize(this, this); }
};

#endif
