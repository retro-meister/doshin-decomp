#ifndef KYOJIN_MAP_HPP
#define KYOJIN_MAP_HPP

class Gfx;

class Map {
public:
	void drawShadow(Gfx&, float, float);
};

class Sky {
public:
	void setFog(Gfx&, float);
};

extern Map* map;
extern Sky* sky;

#endif
