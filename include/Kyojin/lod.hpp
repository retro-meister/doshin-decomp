#ifndef KYOJIN_LOD_HPP
#define KYOJIN_LOD_HPP

#include "Kyojin/camera.hpp"
#include "Kyojin/node.hpp"

class Gfx;
class Object;
class Texture;

struct LOD {
	u8 valid;
	u8 used;
	Object* newObj;
	Object* obj;
	Texture* tex;
	float scale;
	float dist;
	int frame;
};

class LODMgr : public Node {
public:
	LODMgr();

	virtual void initGfx(Gfx& gfx);
	virtual void draw(Gfx& gfx);

	bool addLOD(Object* obj);
	void removeLOD(Object* obj);
	void genLODs(Gfx& gfx);
	void gen(Gfx& gfx, LOD* lod);
	void drawDebug(Gfx& gfx);
	void reset()
	{
		count = 0;
		genCount = 0;
		cursor = 0;
		unusedCount = 0;
		for (int i = 0; i < 300; i++) {
			LOD* lod = &lods[i];
			lod->obj = 0;
			lod->newObj = 0;
			lod->scale = 1.0f;
			lod->valid = 0;
			lod->used = 0;
			lod->frame = 0;
			lod->dist = 0.0f;
		}
	}

	int cursor;
	int count;
	int genCount;
	int unusedCount;
	Camera cam;
	Camera cam2;
	LOD lods[300];
};

extern LODMgr* lodMgr;

#endif
