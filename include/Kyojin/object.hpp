#ifndef KYOJIN_OBJECT_HPP
#define KYOJIN_OBJECT_HPP

#include "Kyojin/node.hpp"
#include "Kyojin/vector.hpp"
#include "Kyojin/matrix.hpp"

class Material;
class Stream;
class Shape;
class Animator;

class CollObj {
public:
	void setSphere(float);

	char pad0[0x90];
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
	virtual void updateCollObj();
	virtual void kill();
	virtual bool pickup();
	virtual void drop();
	virtual void hitGround();
	virtual void load(Stream*);
	virtual void save(Stream*);

	void setRadius(float r)
	{
		_BC = r;
		coll.setSphere(r);
	}

	bool isType(char*);
	void setShape(unsigned int, bool);
	void simpleUpdate();
	void doShapeTick();

	Matrix mtx;
	Vector3 front;
	Vector3 side;
	int id;
	float yOffset;
	Vector3 pos;
	Vector3 vel;
	char pad84[0xC];
	float _90;
	float rotY;
	char pad98[0x14];
	float dist;
	float scale;
	float gravity;
	float radius;
	float _BC;
	float viewDist;
	char padC4[0x8];
	unsigned int type;
	char padD0[0x4];
	int _D4;
	int flags2;
	Shape* shape;
	char padE0[0x4];
	Animator* anim;
	char padE8[0x8];
	bool onGround;
	bool held;
	unsigned char _F2;
	float groundY;
	int flags;
	char padFC[0x10];
	int lodIdx;
	char pad110[0x4];
	float friction;
	float friction2;
	float friction3;
	char pad120[0x1C];
	CollObj coll;
};

class ObjectMgr {
public:
	Object* findClosest(Vector3&, float, char*, Object**, int);
	Object* findClosest(Vector3&, float, unsigned int, Object*);
	Object* findClosest(Vector3&, float, char*, Object*);
};

extern ObjectMgr* objMgr;

#endif
