#ifndef KYOJIN_WATER_HPP
#define KYOJIN_WATER_HPP

#include "Kyojin/node.hpp"
#include "Kyojin/vector.hpp"

class Camera;
class Gfx;
class Texture;

class Water : public Node {
public:
	Water()
	{
		level = 0;
		phase = 0;
		alphaF = 0;
	}
	virtual void update();
	virtual void initGfx(Gfx& gfx);
	virtual void draw(Gfx& gfx);

	void genTexture(Gfx& gfx);

	float phase;
	float level;
	int alpha;
	float alphaF;
};

class WaterReflection : public Node {
public:
	WaterReflection(Camera* c);

	virtual void initGfx(Gfx& gfx);

	void genTexture1(Gfx& gfx);
	void genTexture2(Gfx& gfx);

	Texture* tex;
	Camera* cam;
};

class WaterSplash : public Node {
public:
	struct Ripple {
		Ripple() {}

		Vector3 pos;
		Vector3 vel;
		float life;
		float lifeStep;
		float growSpeed;
		float radius;
	};

	WaterSplash();

	virtual void update();
	virtual void initGfx(Gfx& gfx);
	virtual void draw(Gfx& gfx);

	void add(Vector3& pos, Vector3& vel, float scale);

	Texture* tex;
	Ripple ripples[32];
};

extern Water* water;
extern WaterReflection* waterRef;
extern WaterSplash* waterSplash;

#endif
