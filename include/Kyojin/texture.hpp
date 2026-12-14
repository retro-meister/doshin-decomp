#ifndef KYOJIN_TEXTURE_HPP
#define KYOJIN_TEXTURE_HPP

#ifdef TARGET_PC
#include "pc_heap.hpp"
#endif

class Gfx;
class Colour;
class Stream;

class Texture {
public:
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
#endif
	struct Tile {
		void set(int i, int l, int t, int r, int b)
		{
			id = i;
			x0 = l;
			y0 = t;
			x1 = r;
			y1 = b;
		}
		int getWidth() { return x1 - x0; }
		int getHeight() { return y1 - y0; }

		int id;
		int x0;
		int y0;
		int x1;
		int y1;
	};

	Texture()
	{
		tile = 0;
		tiles = 0;
	}

	virtual void setPixel(Colour&, int, int) {}
	virtual void invalidate() {}
	virtual void setWrap(bool, bool) {}
	virtual int getWidth() { return 0; }
	virtual int getHeight() { return 0; }
	virtual bool loadASync(char*) { return false; }
	virtual void free() {}
	virtual bool checkLoad() { return false; }
	virtual void syncLoad() {}
#ifdef TARGET_PC
	virtual void loadFromRAM(void*, unsigned int) {}
#else
	virtual void loadFromRAM(void*) {}
#endif
	virtual void write(Stream&) {}

	Tile* findTile(int);
	void drawNum(Gfx&, int, int, int, int, float, float);
	void drawTile(Gfx&, Tile*, int, int, float, float);
	void drawTile(Gfx&, int, int, int, float, float);
	void drawCenter(Gfx&, int, int);
	void setTiles(Tile* t) { tiles = t; }

	int tile;
	Tile* tiles;
	bool loading;
};

#endif
