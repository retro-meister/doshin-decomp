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
	Vector3 halfDir;
	Vector3 dir;
	int type;
	int flags;
	float unusedScale;
	float farDist;
	float nearDist;
	float unusedParam;
};

class LightMgr : public Node {
public:
	LightMgr() { reset(); }
	virtual void update() { num = 0; }
	virtual void draw(Gfx&);

	void reset();
	void addLight(Light*);
	Light* getClosest(Vector3&);

	Light* lights[32];
	int num;
};

extern LightMgr* lightMgr;

#endif
