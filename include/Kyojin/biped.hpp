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
	int _1D4;
	char pad1D8[4];
	float turn;
	float _1E0;
	float _1E4;
	float walkSpeed;
	float turnSpeed;
	float _1F0;
	float moveSpeed;
	unsigned char _1F8;
	int waterCount;
	unsigned char stopped;
	unsigned char _201;
	Vector3 moveVec;
	Vector3 camFront;
	Vector3 camSide;
	Vector3 target;
	Controller* controller;
	Controller ctrl;
	Object* heldObj;
};

#endif
