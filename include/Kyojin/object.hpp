#ifndef KYOJIN_OBJECT_HPP
#define KYOJIN_OBJECT_HPP

#include "Kyojin/node.hpp"
#include "Kyojin/vector.hpp"

class Material;
class Stream;

class Object : public Node {
public:
	virtual ~Object();
	virtual void update();
	virtual void draw(Gfx&);
	virtual void genMatrix();
	virtual void applyForce(Vector3, Object*);
	virtual void applyTorque(Vector3, Object*);
	virtual void moveTo(Vector3&);
	virtual void moveTo(float, float);
	virtual void printInfo();
	virtual void drawShape(Gfx&, Material*);
	virtual void updateCollObj();
	virtual void kill();
	virtual void pickup();
	virtual void drop();
	virtual void hitGround();
	virtual void load(Stream*);
	virtual void save(Stream*);

	char pad1C[0x50];
	Vector3 pos;
	char pad78[0x34];
	float dist;
	char padB0[0x8];
	float radius;
	char padBC[0x3C];
	int flags;
	char padFC[0x10];
	int lodIdx;
};

#endif
