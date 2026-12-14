#ifndef KYOJIN_BIPED_HPP
#define KYOJIN_BIPED_HPP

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
	bool faceTo(Object*, float, bool);
	int checkWater();
	void stopWalk();
	void setDefaultFriction();

	unsigned int seed;
	int mode;
	char pad1D4[0x14];
	float walkSpeed;
	float turnSpeed;
	float _1F0;
	char pad1F4[0x74];
};

#endif
