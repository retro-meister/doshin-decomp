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
	void doShapeTick();

	Matrix mtx;
	char pad4C[0x20];
	Vector3 pos;
	Vector3 vel;
	char pad84[0xC];
	float _90;
	float _94;
	char pad98[0x14];
	float dist;
	float size;
	float gravity;
	float radius;
	float _BC;
	float _C0;
	char padC4[0x8];
	unsigned int type;
	char padD0[0x8];
	int flags2;
	Shape* shape;
	char padE0[0x4];
	Animator* anim;
	char padE8[0x8];
	bool onGround;
	bool held;
	float groundY;
	int flags;
	char padFC[0x10];
	int lodIdx;
	char pad110[0x2C];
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
