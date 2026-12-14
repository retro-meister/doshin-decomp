#ifndef KYOJIN_MATRIX_HPP
#define KYOJIN_MATRIX_HPP

#include "Kyojin/vector.hpp"

class Matrix {
public:
	Mtx m;

	void getXAxis(Vector3& v)
	{
		v.x = m[0][0];
		v.y = m[0][1];
		v.z = m[0][2];
	}
	void getZAxis(Vector3& v)
	{
		v.x = m[2][0];
		v.y = m[2][1];
		v.z = m[2][2];
	}
	void getPos(Vector3& v)
	{
		v.x = m[0][3];
		v.y = m[1][3];
		v.z = m[2][3];
	}
	void getZ(Vector3& v)
	{
		v.x = m[2][0];
		v.y = m[2][1];
		v.z = m[2][2];
	}

	void identity() { PSMTXIdentity(m); }
	void translate(const Vector3& v)
	{
		Matrix tmp;
		PSMTXTrans(tmp.m, v.x, v.y, v.z);
		PSMTXConcat(m, tmp.m, m);
	}
	void translate(float x, float y, float z)
	{
		Matrix tmp;
		PSMTXTrans(tmp.m, x, y, z);
		PSMTXConcat(m, tmp.m, m);
	}
	void scale(float s)
	{
		Matrix tmp;
		PSMTXScale(tmp.m, s, s, s);
		PSMTXConcat(m, tmp.m, m);
	}
	void rotate(char axis, float a)
	{
		Matrix tmp;
		PSMTXRotRad(tmp.m, axis, a);
		PSMTXConcat(m, tmp.m, m);
	}
	void lookAt(Vector3& eye, Vector3& target)
	{
		Vector3 up;
		up.x = 0.0f;
		up.y = 1.0f;
		up.z = 0.0f;
		if (eye.x == target.x && eye.z == target.z) {
			target.x += 10.0;
			target.z += 10.0;
		}
		C_MTXLookAt(m, &eye, &up, &target);
	}
};

#endif
