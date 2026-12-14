#ifndef KYOJIN_OBJECT_HPP
#define KYOJIN_OBJECT_HPP

#include "Kyojin/node.hpp"
#include "Kyojin/vector.hpp"
#include "Kyojin/matrix.hpp"
#include "Kyojin/colour.hpp"
#include "Kyojin/material.hpp"

class Stream;
class Shape;
class Animator;

class Plane {
public:
	Vector3 normal;
	float d;
};

class CollObj {
public:
	CollObj()
	{
		type = 1;
		mass = 1.0f;
	}

	Vector3 calcForce(CollObj*);
	bool isTouching(CollObj*);
	void setCylinder(float, float);
	void setSphere(float);

	Vector3 pos;
	float size;
	float radius;
	float height;
	float mass;
	bool touching;
	int type;
};

enum ObjectFlag {
	OBJ_SORTED = 0x2,
	OBJ_SAVED = 0x4,
	OBJ_ACTIVE = 0x8,
	OBJ_ON_SCREEN = 0x10,
	OBJ_SHADOW = 0x20,
	OBJ_RIDES_SURFACE = 0x40,
	OBJ_GROUND = 0x80,
	OBJ_BILLBOARD = 0x100,
	OBJ_BILLBOARD_Y = 0x200,
	OBJ_RIPPLES = 0x400,
	OBJ_LANDING_FX = 0x800,
	OBJ_SHADOW_ALPHA = 0x1000,
	OBJ_SHOCKWAVE = 0x2000,
	OBJ_KILL_BELOW = 0x4000,
};

class Object : public Node {
public:
	Object(int);
	virtual ~Object();
	virtual void update();
	virtual void draw(Gfx&);
	virtual void genMatrix();
	virtual float applyForce(Vector3, Object*);
	virtual void applyTorque(Vector3, Object*);
	virtual void moveTo(Vector3&);
	virtual void moveTo(float, float);
	virtual void printInfo();
	virtual void drawShape(Gfx&, Material*);
	virtual void updateCollObj() { coll[0].pos = pos; }
	virtual void kill();
	virtual bool pickup() { return true; }
	virtual void drop() {}
	virtual void hitGround();
	virtual void load(Stream*) {}
	virtual void save(Stream*) {}

	void setRadius(float r)
	{
		collRadius = r;
		coll[0].setSphere(r);
	}

	bool collMask(Object* o) { return (collisionMask & o->flags2) && (o->collisionMask & flags2); }
	float getMass() { return viewDist * coll[collIdx].mass; }
	bool canCollide(Object* o) { return collMask(o) && !((o->flags2 | flags2) & 0x8000); }

	static unsigned int getMask(int);
	bool isType(char*);
	bool isType(int);
	bool isPer(int);
	bool isEvery(int);
	float distFrom(Object*);
	void getTypeString(char*);
	bool setShape(unsigned int, bool);
	bool onScreen(Gfx&);
	void checkRipple();
	void simpleUpdate();
	void doShapeTick();

	static unsigned int currGUID;

	Matrix mtx;
	Vector3 front;
	Vector3 side;
	unsigned int id;
	float yOffset;
	Vector3 pos;
	Vector3 vel;
	Vector3 viewPos;
	float rotX;
	float rotY;
	float rotZ;
	float screenX;
	float screenY;
	float screenW;
	float screenH;
	float dist;
	float scale;
	float gravity;
	float radius;
	float collRadius;
	float viewDist;
	char padC4[0x4];
	int mapBlockIdx;
	int type;
	int collTimer;
	int collisionMask;
	int flags2;
	Shape* shape;
	unsigned int shapeId;
	Animator* anim;
	Object* mapNext;
	Object* sortNext;
	bool onGround;
	bool held;
	unsigned char inWater;
	bool blockActive;
	float groundY;
	int flags;
	bool unusedFlag;
	char padFD[0xF];
	int lodIdx;
	int unusedIndex;
	float friction;
	float friction2;
	float friction3;
	Plane ground;
	Colour colour;
	int numColl;
	int collIdx;
	CollObj coll[4];
};

class ObjectMgr : public Node {
public:
	ObjectMgr() { searches = 0; }
	virtual ~ObjectMgr() {}
	virtual void update();
	virtual void draw(Gfx&) {}

	int collDetect(Object*, Object**, int);
	int numObjects(int);
	int numObjects(char*);
	Object* findRandom(Vector3&, float, char*);
	Object* find(unsigned int, Object*);
	Object* find(char*, Object*);
	int limitSaveObjects(char*, int);
	int find(unsigned int, Object**, int);
	int numClosest(Vector3&, float, unsigned int);
	int numClosest(Vector3&, float, char*);
	int findClosest(Vector3&, float, char*, Object**, int);
	Object* findClosest(Vector3&, float, unsigned int, Object*);
	Object* findClosest(Vector3&, float, char*, Object*);

	int searches;
	int collChecks;
};

class ObjectSorter : public Node {
public:
	virtual ~ObjectSorter() {}
	virtual void draw(Gfx&);

	Material mat;
	Object** objects;
	int capacity;
	int numObjects;
};

extern ObjectMgr* objMgr;

#endif
