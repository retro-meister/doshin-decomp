#ifndef KYOJIN_CAMERA_HPP
#define KYOJIN_CAMERA_HPP

#include "Kyojin/matrix.hpp"

class Camera {
public:
	Matrix proj;
	Matrix view;
	int type;
	float fov;
	float nearZ;
	float farZ;
	float top;
	float bottom;
	float left;
	float right;
	Vector3 eye;
	Vector3 target;

	void setLookAt(Vector3& from, Vector3& to)
	{
		eye = from;
		target = to;
		view.lookAt(eye, target);
	}

	void setOrtho(float t, float b, float l, float r)
	{
		nearZ = 0.0f;
		farZ = 20000.0f;
		type = 1;
		top = t;
		bottom = b;
		left = l;
		right = r;
		ortho(top, bottom, left, right, nearZ, farZ);
		PSMTXIdentity(view.m);
	}
	void ortho(float t, float b, float l, float r, float n, float f)
	{
		C_MTXOrtho((Mtx44Ptr)proj.m, t, b, l, r, n, f);
	}
};

#endif
