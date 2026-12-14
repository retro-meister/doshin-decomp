#ifndef KYOJIN_CAMERA_HPP
#define KYOJIN_CAMERA_HPP

#ifdef TARGET_PC
#include "pc_heap.hpp"
#endif

#include "Kyojin/matrix.hpp"

class Camera {
public:
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
#endif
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
	Vector3 pos;
	Vector3 target;

	void setLookAt(Vector3& from, Vector3& to)
	{
		pos = from;
		target = to;
		view.lookAt(pos, target);
	}

	void setPersp(float farPlane = 10000.0f)
	{
		fov = 60.0f;
		nearZ = 1.0f;
		farZ = farPlane;
		top = 0.3325f;
		bottom = -0.3325f;
		left = -0.5f;
		right = 0.5f;
		type = 0;
		PSMTXIdentity(view.m);
		frustum(top, bottom, left, right, nearZ, farZ);
	}
	void setPersp(float f, float n, float far, float aspect)
	{
		fov = f;
		nearZ = n;
		farZ = far;
		top = 0.5f * (aspect * 0.5f);
		bottom = -0.5f * (aspect * 0.5f);
		left = -0.5f;
		right = 0.5f;
		type = 0;
		PSMTXIdentity(view.m);
		frustum(top, bottom, left, right, nearZ, farZ);
	}
	void frustum(float t, float b, float l, float r, float n, float f)
	{
		C_MTXFrustum((Mtx44Ptr)proj.m, t, b, l, r, n, f);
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

enum CameraMode {
	CAM_INTRO = 0,
	CAM_FOLLOW = 1,
	CAM_GROW = 2,
	CAM_NIGHTFALL = 4,
	CAM_TOWN_TOUR = 5,
	CAM_ZOOM_WAIT = 9,
	CAM_ZOOM_IN = 10,
	CAM_MONUMENT = 11,
	CAM_ROCKET = 13,
};

class DoshCamera : public Camera {
public:
	DoshCamera();
	void update();
	void setDefaultMode(int, class Object*);
	void setMode(int, class Object*);

	class Object* subject;
	Object* defaultFocus;
	float pitch;
	float yaw;
	float distance;
	float sweep;
	float tilt;
	float sweepSpeed;
	int holdFrames;
	int townIndex;
	float wantedPitch;
	float wantedYaw;
	float wantedDistance;
	int currentMode;
	int defaultMode;
	int modeFrames;
	int mode;
	bool outside;
	bool underwater;
	Object* towns[32];
	int townCount;
};

extern DoshCamera* doshCam;

#endif
