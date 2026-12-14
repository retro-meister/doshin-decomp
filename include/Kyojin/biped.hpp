#ifndef KYOJIN_BIPED_HPP
#define KYOJIN_BIPED_HPP

#include <math.h>
#include "Kyojin/controller.hpp"
#include "Kyojin/object.hpp"

class Biped : public Object {
public:
	Biped(unsigned int);
	virtual void update();

	void turnTo(Vector3, float);
	Vector3 getMoveVector();
	float walkFrom(Vector3&);
	float walkTo(Object*, float, float, bool);
	float walkTo(Object*, float, bool);
	float walkTo(Vector3&, bool);
	float walkToAt(Object* obj, float radius, float ang, bool noWater)
	{
		float dx = 0.0f;
		float dz = 0.0f;
		if (radius > 0.0f) {
			float s = sin(ang);
			dx = radius * -s;
			float c = cos(ang);
			dz = radius * c;
		}
		Vector3 p = obj->pos;
		p.x += dx;
		p.z += dz;
		return walkTo(p, noWater);
	}
	bool faceTo(Object*, float, bool);
	int checkWater();
	void stopWalk();
	void setDefaultFriction();

	unsigned int seed;
	int mode;
	int unused1D4;
	char pad1D8[4];
	float turn;
	float unused1E0;
	float strideScale;
	float walkSpeed;
	float turnSpeed;
	float walkAnimSpeed;
	float moveSpeed;
	unsigned char useStrideScale;
	int waterCount;
	unsigned char stopped;
	unsigned char airControl;
	Vector3 moveVec;
	Vector3 camFront;
	Vector3 camSide;
	Vector3 target;
	Controller* controller;
	Controller ctrl;
	Object* heldObj;
};

#endif
