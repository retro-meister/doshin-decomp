#ifndef KYOJIN_SMOKE_HPP
#define KYOJIN_SMOKE_HPP

#include "Kyojin/material.hpp"
#include "Kyojin/object.hpp"

class Smoke {
public:
	Smoke() {}

	Vector3 pos;
	Vector3 vel;
	float life;
	float size;
	float decay;
	int shade;
};

class SmokeInst : public Object {
public:
	SmokeInst();
	virtual ~SmokeInst() {}
	virtual void update();
	virtual void draw(Gfx&);

	void init(Vector3&, int, int);
	void regen(int);

	Smoke particles[16];
	int lifetime;
	int age;
	bool submerged;
	int style;
	float growth;
	float windAngle;
	float windStrength;
};

class SmokeMgr : public Node {
public:
	SmokeMgr();
	virtual ~SmokeMgr() {}
	virtual void initGfx(Gfx&);

	int add(Vector3&, int, int);
	void set(int, Vector3&);
	void stop(int);
	bool isActive(int);

	SmokeInst instances[20];
	Material mat;
	Material fireMat;
};

extern SmokeMgr* smokeMgr;

#endif
