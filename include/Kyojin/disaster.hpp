#ifndef KYOJIN_DISASTER_HPP
#define KYOJIN_DISASTER_HPP

#include "Kyojin/light.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/object.hpp"
#include "Kyojin/stateanim.hpp"

class Town;

class Tornado : public Object {
public:
	Tornado(Town*, Vector3&);
	virtual ~Tornado() {}
	virtual void update();
	virtual void draw(Gfx&);
	virtual float applyForce(Vector3, Object*);

	void s_wait();
	void s_appear();
	void s_doit();
	void s_die();
	void s_dead();

	static Material mat;

	float heading;
	Town* town;
	int wait;
	int damage;
	int lifetime;
	StateAnimator<Tornado> stateAnim;
};

class RainCloud : public Object {
public:
	RainCloud();
	virtual ~RainCloud() {}
	virtual void update();

	void s_wait();
	void s_norm();
	void s_die();
	void s_dead();

	float animSpeed;
	bool active;
	StateAnimator<RainCloud> stateAnim;
};

class Rain : public Object {
public:
	Rain(Town*, Vector3&);
	virtual ~Rain() {}
	virtual void update();

	static Material mat;

	int lifetime;
	int damage;
	RainCloud* clouds[10];
	Town* town;
};

class Volcano : public Object {
public:
	Volcano(Vector3&);
	virtual ~Volcano() {}
	virtual void update();

	int buildup;
	int eruptionTimer;
	int lifetime;
	float effectScale;
	int heat;
	int terrainColour;
	Light light;
	int smoke[4];
};

class Rock : public Object {
public:
	Rock();
	virtual ~Rock() {}
	virtual void update();
	virtual void initGfx(Gfx&);
	virtual void genMatrix();
	virtual float applyForce(Vector3, Object*);

	void s_die();
	void s_dead();

	StateAnimator<Rock> stateAnim;
	Quaternion rotation;
};

class Fire : public Object {
public:
	Fire(Vector3&, Town*);
	virtual ~Fire();
	virtual void update();

	int smoke;
	int flame;
	int lifetime;
	Light light;
};

#endif
