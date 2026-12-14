#ifndef KYOJIN_MATRIX_HPP
#define KYOJIN_MATRIX_HPP

#include "Kyojin/vector.hpp"

class Matrix {
public:
	Mtx m;

	void getPos(Vector3& v)
	{
		v.x = m[0][3];
		v.y = m[1][3];
		v.z = m[2][3];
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
