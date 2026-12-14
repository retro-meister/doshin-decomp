#ifndef KYOJIN_MAP_HPP
#define KYOJIN_MAP_HPP

#include "Kyojin/camera.hpp"
#include "Kyojin/colour.hpp"
#include "Kyojin/light.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/node.hpp"
#include "Kyojin/vector.hpp"

class Gfx;
class Object;
class Plane;
class Stream;
class Texture;

class MapStat {
public:
	float minHeight;
	float maxHeight;
	Vector3 minPos;
	Vector3 maxPos;
	int water;
	int land;
};

class Map : public Node {
public:
	Map(int, int, class Camera*);
	virtual void update();
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);
	void load(char*, bool);
	void setTreasure(int);
	bool getTreasure(int);
	void clearTreasure(int);
	void setColourIndex(int, int);
	void setColourIndex(float, float, int);
	int getColourIndex(float, float);
	void updateStats(class Stats*);
	void copyObjectParms(Object*, unsigned int);
	void drawDebug1(Gfx&);
	void drawDebug2(Gfx&);
	bool statSearch(Vector3&, float, MapStat*);
	void drawShadow(Gfx&, float, float);
	void drawReflection(Gfx&);
	float getHeight(float, float, Plane*);
	void removeObject(Object*);
	void updateObject(Object*);
	int getObjectSearch(Vector3&, float, Object**);
	bool inWater(float, float);
	bool isGrass(float, float);
	bool isLevel(Vector3&, float, float);
	int getVertex(float, float);
	int getVertexIndex(float, float);
	void moveRadius(float, float, float, float);
	void flattenRadius(float, float, float, float, float);
	void moveVertex(float, float, float);
	void colourVertex(int, int, int, int);
	Object* createObject(int, float, float);
	void loadOverlay(Stream*);
	void saveOverlay(Stream*);

	Node surface;
	char pad38[0xBE4];
	Texture* skirtTex;
	int _C20;
	int grain;
	int spacing;
	Vector3 origin;
	Camera* camera;
	Vector3 min;
	Vector3 max;
	char padC54[0x2028];
	int _2C7C;
	int _2C80;
	float wallTop;
	char pad2C88[0x10];
};

class Sky : public Node {
public:
	Sky();
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);
	void setFog(Gfx&, float);

	Camera cam;
	Material mat;
	Colour skyColour;
	Colour fogColour;
	Colour cloudColour;
};

class Sun : public Node {
public:
	Sun();
	virtual void update();
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);
	float timeInSeconds();
	void setTimeInSeconds(float);
	void drawFlare(Gfx&, Vector3&);

	float darkness()
	{
		float f = 0.0f;
		if (sunPos.y < 5000.0f && time > 0.4) {
			f = (5000.0f - sunPos.y) / 30000.0f;
			if (f > 1.0f) {
				f = 1.0f;
			}
		}
		if (fade14C > 0.0f) {
			f = fade14C;
		}
		return f;
	}

	float speed;
	float time;
	Light light;
	ColourRamp skyRamp;
	ColourRamp fogRamp;
	ColourRamp lightRamp;
	ColourRamp sunRamp;
	Colour skyCol14C;
	Colour fogCol14C;
	Colour lightCol14C;
	Colour sunCol14C;
	Colour skyCol150;
	Colour fogCol150;
	Colour lightCol150;
	Colour sunCol150;
	bool _148;
	bool visible;
	float fade14C;
	float fade150;
	Material mat;
	Material mat2;
	Vector3 sunPos;
	bool _230;
	bool _231;
	bool _232;
	bool _233;
};

extern Map* map;
extern Sky* sky;
extern Sun* sun;

#endif
