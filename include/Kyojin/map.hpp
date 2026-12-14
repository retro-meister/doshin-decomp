#ifndef KYOJIN_MAP_HPP
#define KYOJIN_MAP_HPP

#include "Kyojin/colour.hpp"
#include "Kyojin/light.hpp"
#include "Kyojin/node.hpp"
#include "Kyojin/vector.hpp"

class Gfx;
class Object;
class Plane;
class Stream;
class Texture;

class Map : public Node {
public:
	Map(int, int, class Camera*);
	virtual void update();
	virtual void initGfx(Gfx&);
	virtual void draw(Gfx&);
	void load(char*, bool);
	void setTreasure(int);
	void setColourIndex(int, int);
	void updateStats(class Stats*);
	void copyObjectParms(Object*, unsigned int);
	void drawShadow(Gfx&, float, float);
	void drawReflection(Gfx&);
	float getHeight(float, float, Plane*);
	void removeObject(Object*);
	void updateObject(Object*);
	int getObjectSearch(Vector3&, float, Object**);
	bool inWater(float, float);
	int getVertex(float, float);
	int getVertexIndex(float, float);
	void moveRadius(float, float, float, float);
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
	char padC28[0x14];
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
	void setFog(Gfx&, float);

	char pad1C[0x104];
	Colour fogColour;
	char pad124[0x4];
};

class Sun : public Node {
public:
	Sun();
	void setTimeInSeconds(float);
	float timeInSeconds();

	char pad1C[0x8];
	Light light;
	char pad98[0xB1];
	bool visible;
	char pad14A[0xDA];
	Vector3 sunPos;
	char pad230[2];
	bool _232;
	bool _233;
};

extern Map* map;
extern Sky* sky;
extern Sun* sun;

#endif
