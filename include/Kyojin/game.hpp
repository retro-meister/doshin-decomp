#ifndef KYOJIN_GAME_HPP
#define KYOJIN_GAME_HPP

#include "Kyojin/gamemode.hpp"
#include "Kyojin/light.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/object.hpp"

class NodeDrawer : public Node {
public:
	NodeDrawer(Node* node) : node(node) {}
	virtual void draw(Gfx& gfx) { node->draw(gfx); }
	Node* node;
};

class DoshStartObject : public Object {
public:
	DoshStartObject();
	Vector3 getStartPos();
	Vector3 startPos;
};

class Cloud : public Object {
public:
	Cloud();
	static void loadTextures(Gfx&);
	int _1CC;
};

class DoshShock : public Object {
public:
	DoshShock(float);
	virtual ~DoshShock() {}
	virtual void update();
	virtual void draw(Gfx&);
	virtual float applyForce(Vector3, Object*) { return 0.0f; }

	static void loadTextures(Gfx&);
	static Texture* tex;

	int life;
	int frame;
	bool extraParticles;
	Light light;
};

class Feeling {
public:
	Feeling() {}

	Vector3 pos;
	Vector3 vel;
	float size;
	float dist;
	int icon;
	int age;
	int nearFrames;
	int giveFrames;
};

class FeelingMgr : public Node {
public:
	FeelingMgr();
	virtual ~FeelingMgr() {}
	virtual void update();
	virtual void draw(Gfx&);

	void add(Vector3&, int);

	Feeling feelings[21];
};

class Stars : public Node {
public:
	Stars();
	char pad1C[0x24];
};

class ParticleMgr : public Node {
public:
	class Particle {
	public:
		Particle() {}

		Vector3 pos;
		Vector3 vel;
		int life;
	};

	ParticleMgr();
	virtual ~ParticleMgr();
	virtual void update();
	virtual void draw(Gfx&);

	void add(Vector3&);

	Material mat;
	Particle particles[200];
	int numActive;
};

extern ParticleMgr* partMgr;
extern Window* v1;
extern Window* v2;
extern Menu* pauseMenu;
extern class TimerView* timerView;

#endif
