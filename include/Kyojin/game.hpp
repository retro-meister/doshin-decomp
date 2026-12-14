#ifndef KYOJIN_GAME_HPP
#define KYOJIN_GAME_HPP

#include "Kyojin/gamemode.hpp"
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
	char pad1CC[0x80];
	static void loadTextures(Gfx&);
};

class FeelingMgr : public Node {
public:
	FeelingMgr();
	char pad1C[0x3F0];
};

class Stars : public Node {
public:
	Stars();
	char pad1C[0x24];
};

class ParticleMgr : public Node {
public:
	ParticleMgr();
	char pad1C[0x164C];
};

extern Window* v1;
extern Window* v2;
extern Menu* pauseMenu;
extern class TimerView* timerView;

#endif
