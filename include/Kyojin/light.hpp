#ifndef KYOJIN_LIGHT_HPP
#define KYOJIN_LIGHT_HPP

#include "Kyojin/colour.hpp"
#include "Kyojin/matrix.hpp"

class Light {
public:
	Light();

	Matrix mtx;
	Colour colour;
	int pad34;
	Vector3 pos;
	int pad44[6];
	int type;
	int flags;
	int pad64[4];
};

class LightMgr {
public:
	Light* getClosest(Vector3&);
};

extern LightMgr* lightMgr;

#endif
