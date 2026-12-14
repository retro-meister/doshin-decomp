#include <math.h>
#include <stdio.h>
#ifdef TARGET_PC
#include "byte_order.hpp"
#endif
#include <stdlib.h>
#include "Kyojin/map.hpp"
#include "Kyojin/disaster.hpp"
#include "Kyojin/dosh.hpp"
#include "Kyojin/flock.hpp"
#include "Kyojin/game.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/human.hpp"
#include "Kyojin/hud.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/town.hpp"
#include "Kyojin/tree.hpp"
#include "Kyojin/txtstream.hpp"
#include "Kyojin/water.hpp"

static char* shadowTypes = "Mem*|mem*|tem*|tow*|gun*|mil*|hou*";

int heightMtx[8][2] = {
	{ -1, 1 }, { 0, 1 }, { 1, 1 }, { -1, 0 }, { 1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 }
};

Colour mapCols[16] = {
	Colour(255, 255, 255, 255), Colour(255, 100, 100, 255), Colour(150, 255, 150, 255), Colour(150, 150, 255, 255),
	Colour(255, 200, 50, 255), Colour(100, 100, 100, 255), Colour(255, 0, 0, 255), Colour(240, 240, 240, 255),
	Colour(200, 210, 210, 255), Colour(200, 180, 180, 255), Colour(200, 150, 150, 255), Colour(200, 120, 120, 255),
	Colour(200, 90, 90, 255), Colour(200, 60, 60, 255), Colour(200, 0, 0, 255), Colour(200, 150, 150, 255)
};

static inline void reflectBlocks(Map* m, Gfx& gfx);
static inline void checkObjects(MapBlock& block);
static inline void buildNormals(Map* m);
static inline float blockMargin(const float& size);
static inline float clampColour(float t);
static inline Colour mapLerp(ColourRamp& ramp, int index, float fraction);

Map::Map(int n, int s, Camera* cam)
{
	textureSet = 0;
	blockChanges = 0;
	wallTop = 0.0f;
	heightScale = 1.0f;
	heightCurve = 0.0f;
	texA = 0.0f;
	texB = 0.25f;
	camera = cam;
	grain = n;
	spacing = s;
	int half = grain * spacing / 2;
	min.x = -half;
	min.y = 0.0f;
	min.z = -half;
	max.x = half - 400;
	max.y = 0.0f;
	max.z = half - 400;
	stride = 1;
	blockSize = grain * spacing / 8;
#ifdef TARGET_PC
	blockRadius = std::sqrt(2.0f * (blockSize / 2.0f * blockSize / 2.0f));
#else
	blockRadius = std::sqrtf(2.0f * (blockSize / 2.0f * blockSize / 2.0f));
#endif
	origin.x = -half;
	origin.y = 0.0f;
	origin.z = -half;
	sys->getLog(0)->printf("map: block = %f, rad = %f\n", blockSize, blockRadius);
	for (int i = 0; i < 65; i++) {
		blocks[i].objects = 0;
		blocks[i].geo = 0;
	}
	blocks[64].visible = 1;
#ifdef TARGET_PC
	vertexColourData = doshin_array<unsigned short>(grain * grain);
#else
	vertexColourData = new unsigned short[grain * grain];
#endif
	for (int i = 0; i < grain * grain; i++) {
		vertexColourData[i] = 0;
	}
#ifdef TARGET_PC
	treasure = doshin_array<unsigned char>(grain * grain / 8 / 4);
#else
	treasure = new unsigned char[grain * grain / 8 / 4];
#endif
	for (int i = 0; i < grain * grain / 8 / 4; i++) {
		treasure[i] = 0;
	}
	createPoints();
#ifdef TARGET_PC
	surface.objects = doshin_array<Object*>(128);
#else
	surface.objects = new Object*[128];
#endif
	surface.capacity = 128;
	surface.numObjects = 0;
}

void Map::setTreasure(int i)
{
	i /= 4;
	if (i >= 0 && i < grain * grain) {
		treasure[i / 8] |= 1 << (i & 7);
	}
}

void Map::clearTreasure(int i)
{
	i /= 4;
	if (i >= 0 && i < grain * grain) {
		treasure[i / 8] &= ~(1 << (i & 7));
	}
}

bool Map::getTreasure(int i)
{
	i /= 4;
	if (i >= 0 && i < grain * grain) {
		bool found = (1 << (i & 7)) & treasure[i / 8];
		return found;
	}
	return false;
}

Object* Map::createObject(int id, float x, float z)
{
	Object* obj = 0;
	char name[5];
#ifdef TARGET_PC
	disc::tag(name, id);
#else
	*(int*)name = id;
#endif
	name[4] = 0;
	Vector3 p;
	p = Vector3(x, getHeight(x, z, 0), z);
	int group = (id & ~255) | '*';
	switch (group) {
	case 'anm*':
	case 'dol*':
		obj = flockMgr->add(id, p);
		break;
	case 'mem*':
	case 'Mem*':
		if (id == 'memR' || id == 'MemR') {
			obj = new Rocket;
		} else {
			obj = new Monument(id);
		}
		if (obj->isType(shadowTypes)) {
			obj->flags |= OBJ_SHADOW;
		}
		break;
	case 'rok*':
		obj = new Rock;
		break;
	case 'mar*':
	case 'far*':
	case 'gun*':
	case 'fil*':
	case 'fie*':
	case 'hou*':
	case 'mil*':
	case 'tow*':
	case 'tem*':
	case 'wal*':
		obj = new WorkPlace(id);
		if (obj->isType(shadowTypes)) {
			obj->flags |= OBJ_SHADOW;
		}
		break;
	case 'Tow*':
		obj = new Town(id);
		break;
	case 'man*':
	case 'wom*':
		obj = new Human(id);
		break;
	case 'tr1*':
	case 'tr2*':
	case 'tr3*':
	case 'tr4*':
	case 'tre*':
		obj = new Tree(id);
		obj->flags |= OBJ_SHADOW | OBJ_SHADOW_ALPHA;
		break;
	case 'flo*':
		if (id == 'flo3') {
			obj = new GrudgeFlower(id);
		} else {
			obj = new Flower(id);
		}
		break;
	case 'spo*':
		if (id == 'spos') {
			obj = new DoshStartObject;
		}
		break;
	case 'dos*':
		obj = new Doshin;
		break;
	case 'box*':
		obj = new GiftBox(id);
		obj->flags |= OBJ_SHADOW;
		break;
	default:
		sys->getLog(1)->printf("Unknown object: %s (%x)\n", name, id);
		break;
	}
	if (obj) {
		copyObjectParms(obj, id);
		obj->pos = p;
		obj->flags |= OBJ_SAVED;
		updateObject(obj);
	}
	return obj;
}

inline MapObjectParms* Map::findParms(unsigned int id)
{
	for (int i = 0; i < numParms; i++) {
		if (parms[i].id == id) {
			return &parms[i];
		}
	}
	return 0;
}

void Map::copyObjectParms(Object* obj, unsigned int id)
{
	MapObjectParms* p = findParms(id);
	if (p) {
		obj->type = id;
		obj->viewDist = p->mass;
		obj->scale = p->scale;
		obj->radius = p->radius;
		if (p->collWidth == p->collHeight) {
			obj->setRadius(p->collHeight);
		} else {
			float h = p->collHeight;
			float w = p->collWidth;
			obj->coll[0].setCylinder(w, h);
			obj->collRadius = obj->coll[0].size;
		}
	}
}

void Map::saveOverlay(Stream* stream)
{
	stream->writeInt('YMAP');
	int row = 0;
	for (int z = 0; z < 256; z++, row += 256) {
		Vector3* p = &points->pos[row];
		stream->writeFloat(p->y);
		float last = p->y;
		for (int x = 0; x < 256; x++) {
			float dy = p[x].y - last;
			last = p[x].y;
			if (std::fabs(dy) > 127.0f) {
				stream->writeByte(-128);
				stream->writeShort(dy);
			} else {
				stream->writeByte(dy);
			}
		}
	}
	stream->writeInt('OBJS');
	for (Object* obj = (Object*)objMgr->child; obj; obj = (Object*)obj->next) {
		if ((obj->flags & OBJ_SAVED) && obj->mapBlockIdx != 64) {
			stream->writeInt(obj->type);
			stream->writeInt('POSR');
			stream->writeFloat(obj->pos.x);
			stream->writeFloat(obj->pos.z);
			stream->writeFloat(obj->rotY);
			stream->writeInt('GUID');
			stream->writeInt(obj->id);
			stream->writeInt(0);
			obj->save(stream);
		}
	}
	stream->writeInt(0);
	stream->writeInt(0);
}

void Map::loadOverlay(Stream* stream)
{
	bool done = false;
	while (!done) {
		switch (stream->readInt()) {
		case 0:
			done = true;
			break;
		case 'YMAP': {
			for (int z = 0; z < 256; z++) {
				Vector3* p = &points->pos[z * 256];
				float h = stream->readFloat();
				for (int x = 0; x < 256; x++) {
					int dy = (signed char)stream->readByte();
					if (dy == -128) {
						dy = stream->readShort();
					}
					h += dy;
					p[x].y = h;
				}
			}
			buildNormals(this);
			break;
		}
		case 'OBJS':
			float x = 0.0f, z = 0.0f, rot = 0.0f;
			int id;
			unsigned int guid = 0;
			while (id = stream->readInt()) {
				int tag;
				while (tag = stream->readInt()) {
					switch (tag) {
					case 'POSR':
						x = stream->readFloat();
						z = stream->readFloat();
						rot = stream->readFloat();
						break;
					case 'GUID':
						guid = stream->readInt();
						break;
					}
				}
				unsigned int prev = Object::currGUID;
				Object::currGUID = guid;
				Object* obj = createObject(id, x, z);
				obj->rotY = rot;
				obj->load(stream);
				Object::currGUID = prev;
			}
			break;
		}
	}
}

static inline void buildNormals(Map* m)
{
	for (int i = 0; i < 65535; i++) {
		m->createNormal(i);
	}
}

void Map::load(char* name, bool spawn)
{
	Stream* stream = sys->openDVDFile(name, 1024);
	if (stream) {
		bool done = false;
		while (!done) {
			switch (stream->readInt()) {
			case 'HMAP': {
				Vector3* v = points->pos;
				int i = 0;
				int w = stream->readInt();
				int h = stream->readInt();
				for (int z = 0; z < h; z++) {
					for (int x = 0; x < w; x++) {
						int y = (unsigned char)stream->readByte();
						v[i++].y = y;
					}
				}
				break;
			}
			case 'IDEF': {
				numParms = 0;
				int type;
				while (type = stream->readInt()) {
					if (numParms >= 256) {
						sys->getLog(1)->printf("Too many Map items");
					}
					MapObjectParms* p = &parms[numParms++];
					int tag;
					switch (type) {
					case 'MOBJ':
						while (tag = stream->readInt()) {
							switch (tag) {
							case 'NAME':
								p->id = stream->readInt();
								break;
							case 'MCOL':
								p->colour = stream->readInt();
								break;
							case 'YROT':
								p->rotY = stream->readInt();
								break;
							case 'SCAL':
								p->scale = stream->readInt();
								break;
							case 'COLW':
								p->collWidth = stream->readInt();
								break;
							case 'COLH':
								p->collHeight = stream->readInt();
								break;
							case 'SHPR':
								p->radius = stream->readInt();
								break;
							case 'MASS':
								p->mass = stream->readInt();
								break;
							}
						}
						break;
					case 'COLR':
						while (tag = stream->readInt()) {
							switch (tag) {
							case 'NAME':
								stream->readInt();
								break;
							}
						}
						break;
					case 'MAPP':
						while (tag = stream->readInt()) {
							switch (tag) {
							case 'NAME':
								stream->readInt();
								break;
							case 'HGHT':
								wallTop = stream->readFloat();
								heightScale = stream->readFloat();
								heightCurve = stream->readFloat();
								break;
							case 'TEXA':
								texA = stream->readFloat();
								texB = stream->readFloat();
								break;
							}
						}
						applyHeightScaling();
						break;
					case 'DOSP':
						while (tag = stream->readInt()) {
							switch (tag) {
							case 'SCAL':
								for (int i = 0; i < 16; i++) {
									Doshin::doshScales[i] = stream->readFloat();
								}
								break;
							}
						}
						break;
					case 'HMNP':
						while (tag = stream->readInt()) {
							switch (tag) {
							case 'TSRC':
								Human::townSearchRadius = stream->readFloat();
								break;
							case 'BSRC':
								Human::buildAreaInc = stream->readFloat();
								Human::buildAreaMinRadius = stream->readFloat();
								Human::buildAreaLevelRng = stream->readFloat();
								break;
							case 'BTIM':
								for (int i = 0; i < 4; i++) {
									Human::buildTimes[i] = stream->readFloat();
								}
								break;
							}
						}
						break;
					}
				}
				break;
			}
			case 'IMAP': {
				if (spawn) {
					buildNormals(this);
				}
				int id;
				while (id = stream->readInt()) {
					int vx = stream->readInt();
					int vz = stream->readInt();
					Vector2 pos(origin.x + vx * spacing, origin.z + vz * spacing);
					if (spawn) {
						createObject(id, pos.x, pos.y);
					}
				}
				break;
			}
			case 0:
				done = true;
				break;
			default:
				sys->getLog(1)->printf("Unknown ID");
				break;
			}
		}
		stream->close();
	} else {
		sys->getLog(1)->printf("Cant open Map: %s", name);
	}
}

void Map::applyHeightScaling()
{
	Vector3* v = points->pos;
	int x, z, i = 0;
	for (z = 0; z < 256; z++) {
		for (x = 0; x < 256; x++) {
			float y = v[i].y;
			y = y * heightScale + heightCurve * (y * y) - wallTop;
			if (y < 0.0f) {
				y *= 0.5f;
			}
			v[i++].y = y;
		}
	}
}

void MapBlock::removeObject(Object* obj)
{
	Object* o = objects;
	Object* prev = 0;
	for (; o; o = o->mapNext) {
		if (o == obj) {
			if (prev) {
				prev->mapNext = obj->mapNext;
			} else {
				objects = obj->mapNext;
			}
		}
		prev = o;
	}
}

void Map::updateStats(Stats* s)
{
	int land = 0;
	int sea = 0;
	int width = grain;
	int height = grain;
	int count = width * height;
	Vector3* v = points->pos;
	for (int i = 0; i < count; i++, v++) {
		if (v->y < 0.0f) {
			sea++;
		} else {
			land++;
		}
	}
	s->set(STAT_LANDSIZE, land);
	s->set(STAT_SEASIZE, sea);
}

inline bool Map::getBlock(Vector3& pos, int& x, int& z)
{
	float px, pz;
	pz = pos.z;
	px = pos.x;
	int i = getVertexIndex(px, pz);
	if (i < 0) {
		return false;
	}
	x = (i & 255) / 32;
	z = i / 256 / 32;
	return true;
}

void Map::updateObject(Object* obj)
{
	int x, z;
	int b;
	if (getBlock(obj->pos, x, z)) {
		b = x + z * 8;
	} else {
		b = 64;
	}
	if (obj->mapBlockIdx != b) {
		blockChanges++;
		removeObject(obj);
		obj->mapBlockIdx = b;
		MapBlock& block = blocks[b];
		obj->mapNext = block.objects;
		block.objects = obj;
	}
}

void Map::removeObject(Object* obj)
{
	if (obj->mapBlockIdx != -1) {
		MapBlock& b = blocks[obj->mapBlockIdx];
		b.removeObject(obj);
		obj->mapBlockIdx = -1;
	}
}

int Map::getObjectSearch(Vector3& pos, float radius, Object** out)
{
	int bx, bz;
	int count = 0;
	Vector2 query(pos.x, pos.z);
	float r2 = radius * radius;
	float half = blockSize / 2.0f;
	float r = blockRadius;
	Vector2 center(origin.x + half, origin.z + half);
	float br2 = r * r;
	if (getBlock(pos, bx, bz)) {
		int n = radius / blockSize;
		if (n < 1) {
			n = 1;
		}
		for (int i = -n; i < n + 1; i++) {
			if (bx + i < 0 || bx + i >= 8) {
				continue;
			}
			for (int j = -n; j < n + 1; j++) {
				if (bz + j < 0 || bz + j >= 8) {
					continue;
				}
				int xBlock = i + bx;
				int zBlock = j + bz;
				float dx = query.x - (blockSize * xBlock + center.x);
				float dz = query.y - (blockSize * zBlock + center.y);
				Vector2 delta(dx, dz);
				if (delta.x * delta.x + delta.y * delta.y < r2 + br2) {
					Object* obj = blocks[bx + i + (bz + j) * 8].objects;
					if (obj) {
						out[count++] = obj;
						if (count >= 32) {
							return count;
						}
					}
				}
			}
		}
	}
	return count;
}

int Map::getVertexIndex(float x, float z)
{
	if (x < min.x || x > max.x) {
		return -1;
	}
	if (z < min.z || z > max.z) {
		return -1;
	}
	float dx = x - origin.x;
	float dz = z - origin.z;
	int ix = dx / spacing;
	int iz = dz / spacing;
	return ix + grain * iz;
}

int Map::getVertex(float x, float z)
{
	int half = spacing / 2;
	return getVertexIndex(x + half, z + half);
}

Colour Map::getVtxColour(int x, int z)
{
	int i = x + z * grain;
	Vector3 p = points->pos[i];
	if (vertexColourData[i] & 0xff00) {
		return points->colours[i];
	}
	ColourRamp ramp;
	float t;
	if (p.y < 400.0f) {
		if (p.y > 0.0f) {
			ramp.add(Colour(0, 150, 0, 255));
			ramp.add(Colour(255, 255, 100, 255));
			t = -(p.y - 400.0f) / 400.0f;
		} else {
			ramp.add(Colour(0, 0, 255, 255));
			ramp.add(Colour(0, 0, 50, 255));
			t = -p.y / 500.0f;
		}
	} else {
		ramp.add(Colour(0, 150, 0, 255));
		ramp.add(Colour(100, 100, 100, 255));
		ramp.add(Colour(255, 255, 255, 255));
		t = p.y / 2500.0f;
	}
	t = clampColour(t);
	float f = t * (ramp.num - 1);
	int idx = f;
	float frac = f - idx;
	return mapLerp(ramp, idx, frac);
}

static inline float clampColour(float t)
{
	if (t < 0.0f) {
		t = 0.0f;
	}
	if (t > 1.0f) {
		t = 1.0f;
	}
	return t;
}

static inline Colour mapLerp(ColourRamp& ramp, int index, float fraction)
{
	Colour c;
	Colour* hi;
	Colour* lo;
	hi = &ramp.cols[index + 1];
	lo = &ramp.cols[index];
	c.r = fraction * (hi->r - lo->r) + lo->r;
	c.g = fraction * (hi->g - lo->g) + lo->g;
	c.b = fraction * (hi->b - lo->b) + lo->b;
	c.a = fraction * (hi->a - lo->a) + lo->a;
	return c;
}

bool Map::isGrass(float x, float z)
{
	int i = getVertex(x, z);
	if (i >= 0) {
		if (vertexColourData[i] & 0xfff) {
			return true;
		}
		int c = (vertexColourData[i] >> 12) & 15;
		if (c >= 1 && c <= 4) {
			return true;
		}
	}
	return false;
}

int Map::getColourIndex(float x, float z)
{
	int i = getVertex(x, z);
	if (i >= 0) {
		return (vertexColourData[i] >> 12) & 15;
	}
	return 0;
}

void Map::setColourIndex(int i, int index)
{
	vertexColourData[i] = (vertexColourData[i] & 0xfff) | (index << 12);
	createNormal(i);
}

void Map::setColourIndex(float x, float z, int index)
{
	int i = getVertex(x, z);
	if (i >= 0) {
		setColourIndex(i, index);
	}
}

void Map::createNormal(int i)
{
	Vector3* v = points->pos;
	Vector3* normals = points->normals;
	Colour* cols = points->colours;
	Colour* cols2 = points->colours2;
	float height = v[i].y;
	float alpha = (height - texA) / texB;
	if (alpha < 0.0f) {
		alpha = 0.0f;
	}
	if (alpha > 1.0f) {
		alpha = 1.0f;
	}
	int grass = vertexColourData[i] & 0xfff;
	if (grass > 8) {
		grass = 8;
	}
	float cover = (float)grass / 8.0;
	alpha *= 1.0f - cover;
	cols[i].set(255, 255, 255, 255.0f * alpha);

	float beach = 0.0f;
	if (height < 400.0f) {
		beach = -(height - 400.0f) / 400.0f;
		beach *= 1.0f - cover;
		if (beach < 0.0f) {
			beach = 0.0f;
		}
		if (beach > 1.0f) {
			beach = 1.0f;
		}
		float depth = 0.0f;
		if (height < 0.0f) {
			depth = -height / 600.0f;
			if (depth > 1.0f) {
				depth = 1.0f;
			}
		}
		Colour c1(255, 255, 150, 0);
		Colour c2(100, 200, 200, 0);
		Colour c3(50, 50, 100, 0);
		ColourRamp ramp;
		ramp.add(c1);
		ramp.add(c2);
		ramp.add(c3);
		cols[i] = ramp.get(depth);
		cols[i].a = 255.0f * alpha;
	}
	float snow = 0.0f;
	if (height > 2000.0f) {
		snow = (height - 2000.0f) / 500.0f;
		if (snow > 1.0f) {
			snow = 1.0f;
		}
	}
	int index = (vertexColourData[i] >> 12) & 15;
	if (index) {
		cols[i] *= mapCols[index];
	}
	Colour c;
	int gray = 255.0f * snow;
	c.set(gray, gray, gray, 255.0f * beach);
	cols2[i] = c;
	Vector3 dx, dz, n;
	PSVECSubtract(&v[i + 1], &v[i], &dx);
	PSVECSubtract(&v[i + grain], &v[i], &dz);
	PSVECCrossProduct(&dz, &dx, &n);
	n.normalize();
	normals[i] = n;
	if (niceMap->mapTex) {
		int x = i & 255;
		int z = i >> 8;
		Colour col = Colour(getVtxColour(x, z));
		col.a = 255;
		niceMap->mapTex->setPixel(col, x, z);
	}
}

float Map::radiusHeightDiff(float x, float z, float radius)
{
	float h = getHeight(x, z, 0);
	Vector2 offset;
	float sum = 0.0f;
	float a = 0.0f;
	int count = 6;
	for (int i = 0; i < count; i++) {
		offset.x = radius * -sinf(a);
		offset.y = radius * cosf(a);
		sum += getHeight(x + offset.x, z + offset.y, 0);
		a += 2.0 * PI / (float)count;
	}
	return h - sum / count;
}

float Map::radiusMinMax(float x, float z, float& lo, float& hi, float radius)
{
	Vector2 offset;
	float a = 0.0f;
	int count = 6;
	lo = 100000.0f;
	hi = -100000.0f;
	for (int i = 0; i < count; i++) {
		offset.x = radius * -sinf(a);
		offset.y = radius * cosf(a);
		float y = getHeight(x + offset.x, z + offset.y, 0);
		if (y < lo) {
			lo = y;
		}
		if (y > hi) {
			hi = y;
		}
		a += 2.0 * PI / (float)count;
	}
	float h = getHeight(x, z, 0);
	if (h < lo) {
		lo = h;
	}
	if (h > hi) {
		hi = h;
	}
	return h;
}

bool Map::isLevel(Vector3& pos, float radius, float tol)
{
	float lo, hi;
	float h = radiusMinMax(pos.x, pos.z, lo, hi, radius);
	if (lo - h < -tol) {
		return false;
	}
	if (hi - h > tol) {
		return false;
	}
	return true;
}

void Map::moveVertex(int i, float dy)
{
	if (i < 0) {
		return;
	}
	Vector3* v = points->pos;
	int k, j;
	int x = i & 255;
	int z = i >> 8;
	for (j = -3; j <= 3; j++) {
		for (k = -3; k <= 3; k++) {
			int idx = i + j * grain + k;
			if (idx >= 0 && idx < numPoints) {
				int dx2 = k * k;
				int dz2 = j * j;
				int d2 = dx2 + dz2;
#ifdef TARGET_PC
				float t = 1.0f - std::sqrt(static_cast<float>(d2)) / 3.0f;
#else
				float t = 1.0f - std::sqrtf(d2) / 3.0f;
#endif
				int vx = x + k;
				int vz = z + j;
				if (vx <= 6 || vx >= 250 || vz <= 6 || vz >= 250) {
					t = 0.0f;
				}
				if (t < 0.0f) {
					t = 0.0f;
				}
				float y = v[idx].y + dy * t;
				if (y < -1000.0f) {
					y = -1000.0f;
				}
				if (y > 3000.0f) {
					y = 3000.0f;
				}
				v[idx].y = y;
			}
		}
	}
	for (j = -3; j <= 3; j++) {
		for (k = -3; k <= 3; k++) {
			int idx = i + j * grain + k;
			if (idx >= 0 && idx < numPoints) {
				createNormal(idx);
			}
		}
	}
}

bool Map::statSearch(Vector3& pos, float radius, MapStat* s)
{
	int i = getVertex(pos.x, pos.z);
	if (i < 0) {
		return false;
	}
	int n = radius / spacing;
	if (n < 0) {
		n = 1;
	}
	s->water = 0;
	s->land = 0;
	s->minHeight = 100000.0f;
	s->maxHeight = -100000.0f;
	Vector3* v = points->pos;
	for (int j = -n; j <= n; j++) {
		for (int k = -n; k <= n; k++) {
			int idx = i + j * grain + k;
			if (idx >= 0 && idx < numPoints) {
				float h = v[idx].y;
				if (h < s->minHeight) {
					s->minHeight = h;
					s->minPos = v[idx];
				}
				if (h > s->maxHeight) {
					s->maxHeight = h;
					s->maxPos = v[idx];
				}
				if (h < 0.0f) {
					s->water++;
				} else {
					s->land++;
				}
			}
		}
	}
	return true;
}

void Map::colourVertex(int i, int radius, int colour, int mode)
{
	if (i < 0) {
		return;
	}
	int r2 = radius * radius;
	for (int z = -radius; z <= radius; z++) {
		for (int x = -radius; x <= radius; x++) {
			int idx = i + z * grain + x;
			if (idx >= 0 && idx < numPoints) {
				int dx2 = x * x;
				int dz2 = z * z;
				int d2 = dx2 + dz2;
				if (d2 < r2) {
					if (mode == 0) {
						float t = 1.0 - (float)d2 / (float)r2;
						if (t < 0.0f) {
							t = 0.0f;
						}
						if (t > 1.0f) {
							t = 1.0f;
						}
						vertexColourData[idx] += (int)(colour * t);
					} else {
						vertexColourData[idx] = (colour << 12) | (vertexColourData[idx] & 0xfff);
					}
					createNormal(idx);
				}
			}
		}
	}
}

void Map::moveVertex(float x, float z, float dy)
{
	int i = getVertex(x, z);
	if (i > 0) {
		moveVertex(i, dy);
	}
}

void Map::moveRadius(float x, float z, float dy, float radius)
{
	if (radius > 600.0f) {
		radius = 600.0f;
	}
	float limit = 50.0f;
	dy *= 0.125f;
	float a = 0.0f;
	for (int i = 0; i < 8; i++) {
		Vector2 p;
		p.x = radius * -sinf(a);
		p.y = radius * cosf(a);
		p.x += x;
		p.y += z;
		a += 2.0 * PI / 8.0;
		float dh = map->radiusHeightDiff(p.x, p.y, 200.0f);
		if (dy < 0.0f) {
			if (dh > -limit) {
				map->moveVertex(p.x, p.y, dy);
			}
		} else if (dh < limit) {
			map->moveVertex(p.x, p.y, dy);
		}
	}
}

void Map::flattenRadius(float x, float y, float z, float radius, float amount)
{
	int i = getVertexIndex(x, z);
	if (i < 0) {
		return;
	}
	if (radius < grain) {
		radius = grain;
	}
	Vector3* v = points->pos;
	float step = grain;
	int n = radius / step;
	float r2 = radius * radius;
	for (int j = -n; j <= n; j++) {
		for (int k = -n; k <= n; k++) {
			Vector2 offset(k * grain, j * grain);
			float d2 = offset.x * offset.x + offset.y * offset.y;
			if (d2 <= r2) {
				int idx = i + j * grain + k;
				if (idx >= 0 && idx < numPoints) {
					float d = v[idx].y - y;
					if (d > 0.0f) {
						if (d > amount) {
							d = amount;
						}
						float t = d2 / r2;
						if (t > 1.0f) {
							t = 1.0f;
						}
						v[idx].y -= d * (1.0 - t);
					}
					createNormal(idx);
				}
			}
		}
	}
}

bool Map::inWater(float x, float z)
{
	return getHeight(x, z, 0) < water->level;
}

float Map::getHeight(float x, float z, Plane* plane)
{
	int i = getVertexIndex(x, z);
	if (i < 0) {
		return -1000000.0f;
	}
	Vector3* v = points->pos;
	int b, a, c;
	if (x - v[i].x < z - v[i].z) {
		a = i;
		b = i + grain;
		c = i + (grain + 1);
	} else {
		c = i;
		b = i + 1;
		a = i + grain + 1;
	}
	Plane p;
	Vector3 e1, e2;
	float y;
	PSVECSubtract(&v[a], &v[b], &e1);
	PSVECSubtract(&v[c], &v[b], &e2);
	PSVECCrossProduct(&e2, &e1, &p.normal);
	p.normal.normalize();
	p.d = v[b].dot(p.normal);
	if (plane) {
		*plane = p;
	}
	y = -(p.normal.x * x + p.normal.z * z - p.d) / p.normal.y;
	return y;
}

void Map::createPoints()
{
	int n = grain;
	int count = n * n;
	points = new VtxBuffer;
	numPoints = count;
#ifdef TARGET_PC
	Vector3* v = doshin_array<Vector3>(count);
	Colour* c1 = doshin_array<Colour>(count);
	Colour* c2 = doshin_array<Colour>(count);
	Vector3* normals = doshin_array<Vector3>(count);
#else
	Vector3* v = new Vector3[count];
	Colour* c1 = new Colour[count];
	Colour* c2 = new Colour[count];
	Vector3* normals = new Vector3[count];
#endif
	{
		VtxBuffer* buffer = points;
		buffer->pos = v;
		buffer->numPos = count;
	}
	{
		VtxBuffer* buffer = points;
		buffer->colours = c1;
		buffer->numColours = count;
	}
	{
		VtxBuffer* buffer = points;
		buffer->colours2 = c2;
		buffer->numColours2 = count;
	}
	{
		VtxBuffer* buffer = points;
		buffer->normals = normals;
		buffer->numNormals = count;
	}
	int index = 0;
	for (int z = 0; z < n; z++) {
		for (int x = 0; x < n; x++) {
			float f = fabsf(sinf(x / 6.0f) - cosf(z / 6.0f));
			float noise = f * (rand() & 255);
			Vector3* p = v + index;
			float px = origin.x + x * spacing;
			float pz = origin.z + z * spacing;
			float h = 600.0f * f + noise;
			float py = h + origin.y;
			p->x = px;
			p->y = py;
			p->z = pz;
			index++;
		}
	}
}

void Map::initGfx(Gfx& gfx)
{
	int z, x;
	int size = grain / 8;
	for (z = 0; z < 8; z++) {
		for (x = 0; x < 8; x++) {
			MapBlock& block = blocks[x + z * 8];
			int start = x * size + grain * (z * size);
			int w = size;
			int h = size;
			if (z == 7) {
				h -= 2;
			}
			if (x == 7) {
				w -= 2;
			}
			block.nearGeo = createGeo(gfx, start, w + 1, h + 1, 1, false);
			block.farGeo = createGeo(gfx, start, w / 2 + 1, h / 2 + 1, 2, false);
			block.nearGeo->lodLevel = 1;
			block.farGeo->lodLevel = 2;
			block.geo = block.nearGeo;
		}
	}
	switch (textureSet) {
	case 2:
		grassTex = gfx.loadTexture("/doshin/textures/grass2.tpl");
		rockTex = gfx.loadTexture("/doshin/textures/wood.tpl");
		skirtTex = gfx.loadTexture("/doshin/textures/jbeans.tpl");
		break;
	case 1:
	case 3:
		grassTex = gfx.loadTexture("/doshin/textures/grass2.tpl");
		rockTex = gfx.loadTexture("/doshin/textures/wood.tpl");
		skirtTex = gfx.loadTexture("/doshin/textures/wicker.tpl");
		break;
	case 0:
	default:
		grassTex = gfx.loadTexture("/doshin/textures/grass2.tpl");
		rockTex = gfx.loadTexture("/doshin/textures/rock1.tpl");
		skirtTex = gfx.loadTexture("/doshin/textures/sand2.tpl");
		break;
	}
	groundMat.addTexture(grassTex, 11);
	groundMat.addTexture(rockTex);
	groundMat.addTexture(skirtTex);
	groundMat.addTexture(gfx.waterTex, 12);
	groundMat.addTexture(gfx.whiteTex, 10);
	groundMat.mode = 21;
	groundMat.flags = 0x103;
	groundMat.specular.set(255, 255, 255, 120);

	farMat.addTexture(grassTex, 11);
	farMat.addTexture(rockTex);
	farMat.addTexture(skirtTex);
	farMat.mode = 22;
	farMat.flags = 0x103;

	reflectionMat.addTexture(grassTex, 11);
	reflectionMat.addTexture(rockTex);
	reflectionMat.addTexture(skirtTex);
	reflectionMat.addTexture(gfx.whiteTex, 10);
	reflectionMat.flags = 0x103;
	reflectionMat.mode = 16;
	reflectionMat.zMode = 2;
	reflectionMat.alpha = 255;
	shadowGeo = createGeo(gfx, 0, 8, 8, 1, true);
	shadowGeo->dynamic = true;
}

void Map::drawShadow(Gfx& gfx, float x, float z)
{
	float offset = spacing * 2 / 2.0f;
	x -= offset;
	z -= offset;
	int i = getVertexIndex(x, z);
	if (i >= 0) {
		createStrips(shadowGeo->indices, i, 4, 4, 1);
		Matrix m;
		m.identity();
		gfx.loadMatrix(&m, true);
		gfx.loadShadowMatrix(&m, 1.0f);
		gfx.drawGeo(shadowGeo);
	}
}

Geo* Map::createGeo(Gfx& gfx, int start, int w, int h, int step, bool dynamic)
{
	int vlen = (h - 1) * (2 * (w * stride) + 1) + 1;
#ifdef TARGET_PC
	short* indices = doshin_array<short>(vlen + stride);
#else
	short* indices = new short[vlen + stride];
#endif
	Geo* geo = gfx.createGeo();
	geo->primType = 2;
	geo->sharedIndex = true;
	geo->vtxBuffer = points;
	geo->indices = indices;
	geo->numIndices = vlen;
	geo->flags = 1;
	geo->dynamic = dynamic;
	int sl = createStrips(indices, start, w, h, step);
	if (sl != vlen) {
#ifdef VERSION_PAL
		const int line = 1596;
#else
		const int line = 1587;
#endif
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "map.cpp", line, "sl == vlen");
	}
	if (!geo->dynamic) {
		gfx.compileGeo(geo);
#ifdef TARGET_PC
		doshin_free(indices);
#else
		delete[] indices;
#endif
		geo->indices = 0;
		geo->numIndices = 0;
	}
	return geo;
}

int Map::createStrips(short* indices, int start, int w, int h, int step)
{
	int row = grain * step;
	short* p = indices;
	for (int z = 0; z < h - 1; z++) {
		*p++ = w * 2;
		for (int x = 0; x < w; x++) {
			int i = start + (z * row + x * step);
			p[0] = i + row;
			p[1] = i;
			p[2] = i + step + row;
			p += 2 * stride;
		}
	}
	*p++ = 0;
	return p - indices;
}

inline void MapBlock::update(bool force)
{
	bool active = (geo != 0) | force;
	Object* first = objects;
	Object* next;
	for (Object* o = first; o; o = next) {
		o->blockActive = active;
		next = o->mapNext;
		if (!o->hidden) {
			o->update();
		} else if (!o->refs) {
			delete o;
		}
	}
}

void Map::update()
{
	for (int i = 0; i < 64; i++) {
		blocks[i].update(false);
	}
	blocks[64].update(true);
	checkObjects(blocks[64]);
}

static inline void checkObjects(MapBlock& block)
{
	for (Object* obj = block.objects; obj; obj = obj->mapNext) {
		if (obj->pos.y < -10000.0f && (obj->flags & OBJ_KILL_BELOW)) {
			obj->kill();
		}
	}
}

static inline void scaleMapMatrix(Matrix& m, float y)
{
	Matrix tmp;
	PSMTXScale(tmp.m, 0.0f, y, 0.0f);
	PSMTXConcat(m.m, tmp.m, m.m);
}

void Map::draw(Gfx& gfx)
{
	struct Cursor {
		int x, z;
	};
	Material* last = 0;
	Material* mat;
	Material* nearMat;
	int z, x;
	Matrix m;
	Cursor cursor;
	m.identity();
	gfx.loadMatrix(&m, true);
	gfx.startTimerTag(1);
	float height = camera->pos.y - water->level;
	if (height > 4000.0f) {
		height = 4000.0f;
	}
	float alpha = 2.0f * water->alphaF;
	if (doshCam->outside) {
		alpha = 0.0f;
	} else {
		alpha += height / 4000.0f;
	}
	if (alpha < 1.0f) {
		float minAlpha = height >= 0.0f ? 0.4f : 0.2f;
		if (alpha < minAlpha) {
			alpha = minAlpha;
		}
		nearMat = &groundMat;
		groundMat.specular.set(255, 255, 255, 255.0f * alpha);
	} else {
		nearMat = &farMat;
	}
	scaleMapMatrix(m, -1.0f / 3000.0f);
	m.translate(Vector3(0.0f, -water->level, 0.0f));
	gfx.loadModMatrix(&m);
	gfx.loadMapMatrices(0.001f, 0.0005f);

	int margin = blockMargin(blockSize);
	float farZ = camera->farZ + margin;
	float nearZ = camera->nearZ - margin;
	float lod2 = 0.6 * (farZ - nearZ) + nearZ;
	float lod1 = 0.4 * (farZ - nearZ) + nearZ;
	float extra = 400.0f;
	if (camera->pos.y > 2000.0f) {
		extra = 2000.0f;
	}
	Matrix* view = gfx.getViewMtx();
	float half = blockSize / 2.0f;
	for (z = 0; z < 8; z++) {
		for (x = 0; x < 8; x++) {
			MapBlock& b = blocks[x + z * 8];
			Vector3 p(half + (x * blockSize + origin.x), 0.0f, half + (z * blockSize + origin.z));
			PSMTXMultVec(view->m, &p, &p);
			b.viewPos = p;
			b.visible = 0;
			if (p.z < blockRadius && -p.z < 18000.0f + blockRadius) {
				if (p.z >= -100.0f) {
					p.z = -100.0f;
				}
				float r = blockRadius + extra;
				Vector3 extent(r, -r, p.z);
				gfx.projectView(extent);
				extent.x -= gfx.viewW / 2.0f;
				extent.y -= gfx.viewH / 2.0f;
				gfx.projectView(p);
				if (p.x >= -extent.x && p.x <= gfx.viewW + extent.x &&
				    p.y >= -extent.y && p.y <= gfx.viewH + extent.y) {
					b.visible = 1;
				}
			}
		}
	}
	for (cursor.z = 0; cursor.z < 8; cursor.z++) {
		for (cursor.x = 0; cursor.x < 8; cursor.x++) {
			int index = cursor.x + cursor.z * 8;
			MapBlock& b = blocks[index];
			if (!b.visible) {
				b.geo = 0;
				b.lod = 0;
				continue;
			}
			if (-b.viewPos.z > lod2) {
				b.lod = 3;
			} else if (-b.viewPos.z > lod1) {
				b.lod = 2;
			} else {
				b.lod = 1;
			}
			Geo* geo = 0;
			switch (b.lod) {
			case 3:
				geo = blocks[index].farGeo;
				mat = &farMat;
				break;
			case 2:
				geo = blocks[index].nearGeo;
				mat = &farMat;
				break;
			case 1:
				geo = blocks[index].nearGeo;
				mat = nearMat;
				break;
			}
			if (last != mat) {
				gfx.useMaterial(mat);
				last = mat;
			}
			b.geo = geo;
			if (geo) {
				gfx.drawGeo(geo);
			}
		}
	}
	int k;
	surface.numObjects = k = 0;
	for (; k < 65; k++) {
		if (blocks[k].visible) {
			for (Object* o = blocks[k].objects; o; o = o->mapNext) {
				if (o->flags & OBJ_SORTED) {
					if ((o->flags & OBJ_ACTIVE) && surface.numObjects < surface.capacity) {
						surface.objects[surface.numObjects++] = o;
					}
				} else {
					o->draw(gfx);
				}
			}
		}
	}
	char str[32];
	sprintf(str, "sort: %d ", surface.numObjects);
	blockChanges = 0;
	gfx.stopTimerTag(1);
}

static inline float blockMargin(const float& size)
{
	return size / 2.0f;
}

void Map::drawReflection(Gfx& gfx)
{
	Matrix m;
	Vector3 v;
	Matrix scale, trans;
	m.identity();
	PSMTXScale(scale.m, 0.0f, 0.0001f, 0.0f);
	PSMTXConcat(m.m, scale.m, m.m);
	v.x = 0.0f;
	v.y = 120.0f - water->level;
	v.z = 0.0f;
	PSMTXTrans(trans.m, v.x, v.y, v.z);
	PSMTXConcat(m.m, trans.m, m.m);
	gfx.loadModMatrix(&m);
	gfx.loadMapMatrices(0.001f, 0.0005f);
	gfx.useMaterial(&reflectionMat);
	{
		Matrix ident;
		ident.identity();
		gfx.loadMatrix(&ident, true);
	}
	reflectBlocks(this, gfx);
}

static inline void reflectBlocks(Map* m, Gfx& gfx)
{
	for (int i = 0; i < 64; i++) {
		int lod = m->blocks[i].lod;
		switch (lod) {
		case 0:
			break;
		case 1:
			gfx.drawGeo(m->blocks[i].nearGeo);
			break;
		case 2:
			gfx.drawGeo(m->blocks[i].farGeo);
			break;
		}
	}
}

void Map::drawGrid(Gfx& gfx, float x, float y, float size)
{
	Material nearMat, farMat, cameraMat;
	nearMat.colour.set(255, 255, 255, 144);
	nearMat.type = 2;
	nearMat.blend = 0;
	farMat = nearMat;
	farMat.colour.set(128, 128, 128, 144);
	cameraMat = nearMat;
	cameraMat.colour.set(255, 255, 255, 255);
	for (int j = 0; j < 8; j++) {
		for (int i = 0; i < 8; i++) {
			Geo* geo = blocks[i + j * 8].geo;
			if (geo) {
				if (geo->lodLevel == 1) {
					gfx.useMaterial(&nearMat);
				} else {
					gfx.useMaterial(&farMat);
				}
				gfx.drawRectangle(i * size + x, j * size + y, size - 1.0f, size - 1.0f);
			} else {
				gfx.useMaterial(&nearMat);
				gfx.drawFrame(i * size + x, j * size + y, size, size);
			}
		}
	}
	gfx.useMaterial(&cameraMat);
	float scale = 8.0f * size / (spacing * grain);
	float dx = scale * (camera->pos.x - origin.x) - 2.0f;
	float dz = scale * (camera->pos.z - origin.z) - 2.0f;
	gfx.setColour(Colour::RED);
	gfx.drawRectangle(x + dx, y + dz, 5.0f, 5.0f);
}

void Map::drawDebug1(Gfx& gfx)
{
	drawGrid(gfx, 20.0f, 40.0f, 10.0f);
}

void Map::drawDebug2(Gfx& gfx)
{
	int x = 20;
	int y = 40;
	drawGrid(gfx, x, y, 50.0f);
	Material mat;
	mat.colour.set(0, 0, 0, 255);
	mat.type = 2;
	mat.blend = 0;
	gfx.useMaterial(&mat);
	for (int j = 0; j < 8; j++) {
		for (int i = 0; i < 8; i++) {
			for (Object* obj = blocks[i + j * 8].objects; obj; obj = obj->mapNext) {
				float scale = 400.0f / (spacing * grain);
				float dx = scale * (obj->pos.x - origin.x) - 2.0f;
				float dz = scale * (obj->pos.z - origin.z) - 2.0f;
				gfx.setColour(obj->colour);
				gfx.drawRectangle(x + dx, y + dz, 5.0f, 5.0f);
			}
		}
	}
	float step = 400.0f / 256.0f;
	int i, j;
	gfx.setColour(Colour::BLUE);
	for (j = 0; j < 256; j++) {
		for (i = 0; i < 256; i++) {
			if (getTreasure(j * 256 + i)) {
				gfx.drawRectangle(i * step + x - 1.0f, j * step + y - 1.0f, 3.0f, 3.0f);
			}
		}
	}
}
