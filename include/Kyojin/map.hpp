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

class Map {
public:
	void drawShadow(Gfx&, float, float);
	void drawReflection(Gfx&);
	float getHeight(float, float, Plane*);
	void removeObject(Object*);
	void updateObject(Object*);
	int getObjectSearch(Vector3&, float, Object**);
	bool inWater(float, float);
	int getVertex(float, float);
	void moveVertex(float, float, float);
	void colourVertex(int, int, int, int);
	Object* createObject(int, float, float);
	void loadOverlay(Stream*);
	void saveOverlay(Stream*);

	char pad0[0xc1c];
	Texture* skirtTex;
	char padC20[0x1c];
	Vector3 min;
	Vector3 max;
	char padC54[0x2030];
	float wallTop;
	char pad2C88[0x10];
};

class Sky : public Node {
public:
	void setFog(Gfx&, float);

	char pad1C[0x104];
	Colour fogColour;
	char pad124[0x4];
};

class Sun : public Node {
public:
	float timeInSeconds();

	char pad1C[0x8];
	Light light;
	char pad98[0xB1];
	bool visible;
	char pad14A[0xE8];
	bool _232;
	bool _233;
};

extern Map* map;
extern Sky* sky;
extern Sun* sun;

#endif
