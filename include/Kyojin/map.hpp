#ifndef KYOJIN_MAP_HPP
#define KYOJIN_MAP_HPP

#include "Kyojin/camera.hpp"
#include "Kyojin/colour.hpp"
#include "Kyojin/light.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/object.hpp"
#include "Kyojin/vector.hpp"

class Gfx;
class Geo;
class VtxBuffer;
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

class MapBlock {
public:
	MapBlock() {}
	void removeObject(Object*);
	void update(bool);

	Geo* nearGeo;
	Geo* farGeo;
	Geo* geo;
	Vector3 viewPos;
	signed char visible;
	Object* objects;
	int unused20;
	int lod;
};

struct MapObjectParms {
	unsigned int id;
	int colour;
	int rotY;
	int scale;
	int collWidth;
	int collHeight;
	int radius;
	int mass;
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

	void applyHeightScaling();
	float radiusMinMax(float, float, float&, float&, float);
	float radiusHeightDiff(float, float, float);
	Colour getVtxColour(int, int);
	void createNormal(int);
	void moveVertex(int, float);
	void createPoints();
	Geo* createGeo(Gfx&, int, int, int, int, bool);
	int createStrips(short*, int, int, int, int);
	void drawGrid(Gfx&, float, float, float);
	bool getBlock(Vector3&, int&, int&);
	MapObjectParms* findParms(unsigned int);

	ObjectSorter surface;
	VtxBuffer* points;
	MapBlock blocks[65];
	unsigned char* treasure;
	Material groundMat;
	Material reflectionMat;
	Material farMat;
	Texture* grassTex;
	Texture* rockTex;
	Texture* skirtTex;
	int blockChanges;
	int grain;
	int spacing;
	Vector3 origin;
	Camera* camera;
	Vector3 min;
	Vector3 max;
	MapObjectParms parms[256];
	int numParms;
	Geo* shadowGeo;
	float blockSize;
	float blockRadius;
	int numPoints;
	int stride;
	char pad2C6C[0x10];
	int textureSet;
	unsigned short* vertexColourData;
	float wallTop;
	float heightScale;
	float heightCurve;
	float texA;
	float texB;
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
	bool jashinMode;
	bool visible;
	float fade14C;
	float fade150;
	Material mat;
	Material mat2;
	Vector3 sunPos;
	bool dinnerTime;
	bool lunchTime;
	bool night;
	bool afterLunch;
};

extern Map* map;
extern Sky* sky;
extern Sun* sun;

#endif
