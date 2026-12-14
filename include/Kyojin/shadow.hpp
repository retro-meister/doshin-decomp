#ifndef KYOJIN_SHADOW_HPP
#define KYOJIN_SHADOW_HPP

#include "Kyojin/camera.hpp"
#include "Kyojin/light.hpp"
#include "Kyojin/node.hpp"

class Gfx;
class Object;
class Texture;

class Shadow {
public:
	Shadow() {}

	void draw(Gfx& gfx);

	Vector3 pos;
	Light light;
	Texture* tex;
	float alpha;
};

class ShadowMgr : public Node {
public:
	ShadowMgr();

	virtual void initGfx(Gfx& gfx);
	virtual void draw(Gfx& gfx);

	void genShadows(Gfx& gfx);
	void addShadow(Object* obj);
	void removeShadow(Object* obj);

	Camera shadowCam;
	Camera screenCam;
	Shadow shadows[16];
	Object* objects[16];
	int numObjects;
	int numShadows;
};

extern ShadowMgr* shadMgr;

#endif
