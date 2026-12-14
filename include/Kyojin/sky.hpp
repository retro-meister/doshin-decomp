#ifndef KYOJIN_SKY_HPP
#define KYOJIN_SKY_HPP

#include <math.h>
#include "Kyojin/colour.hpp"
#include "Kyojin/node.hpp"
#include "Kyojin/object.hpp"
#include "Kyojin/vector.hpp"

class Gfx;
class Texture;

class Cloud : public Object {
public:
	Cloud();
	virtual void update();
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);

	static void loadTextures(Gfx&);

	static Texture* clTex[4];

	Texture* tex;
};

class Stars : public Node {
public:
	Stars();
	virtual void draw(Gfx&);
	void drawSStar(Gfx&);

	unsigned int rnd()
	{
		return ((s1 = 36969 * (s1 & 65535) + (s1 >> 16)) << 16) + (s2 = 18000 * (s2 & 65535) + (s2 >> 16));
	}

	unsigned int s1;
	unsigned int s2;
	Vector3 pos;
	Vector3 vel;
	int timer;
};

class StarSpiral : public Object {
public:
	StarSpiral(float r, float h) : Object('StaS')
	{
		spiralRadius = r;
		spiralHeight = h;
		spin = 0.0f;
		phase = 0.0f;
		flags |= OBJ_SORTED;
#ifdef TARGET_PC
		radius = std::sqrt(r * r + h * h);
#else
		radius = std::sqrtf(r * r + h * h);
#endif
		ramp.add(Colour::WHITE);
	}
	virtual void update();
	virtual void draw(Gfx&);

	float spin;
	float phase;
	Stars stars;
	float spiralRadius;
	float spiralHeight;
	ColourRamp ramp;
};

#endif
