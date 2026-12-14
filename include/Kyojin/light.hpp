#ifndef KYOJIN_LIGHT_HPP
#define KYOJIN_LIGHT_HPP

#include "Kyojin/colour.hpp"
#include "Kyojin/matrix.hpp"

class Light {
public:
	Light();

	Matrix mtx;
	Colour colour;
	Colour ambient;
	Vector3 pos;
	Vector3 dir;
	Vector3 atten;
	int type;
	int flags;
	float f64;
	float f68;
	float f6c;
	float f70;
};

class LightMgr {
public:
	Light* getClosest(Vector3&);
};

extern LightMgr* lightMgr;

#endif
