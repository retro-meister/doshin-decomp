#ifndef KYOJIN_LIGHT_HPP
#define KYOJIN_LIGHT_HPP

#include "Kyojin/colour.hpp"
#include "Kyojin/matrix.hpp"
#include "Kyojin/node.hpp"

class Light {
public:
	Light();
	void initFireLight(Vector3&);

	Matrix mtx;
	Colour colour;
	Colour ambient;
	Vector3 pos;
	int pad44[3];
	Vector3 dir;
	int type;
	int flags;
	float _64;
	float _68;
	float _6C;
	float _70;
};

class LightMgr : public Node {
public:
	LightMgr() { reset(); }
	virtual void update();
	virtual void draw(Gfx&);
	void reset();
	char pad1C[0x84];
	Light* getClosest(Vector3&);
	void addLight(Light*);
};

extern LightMgr* lightMgr;

#endif
