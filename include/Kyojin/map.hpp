#ifndef KYOJIN_MAP_HPP
#define KYOJIN_MAP_HPP

#include "Kyojin/node.hpp"

class Gfx;

class Map {
public:
	void drawShadow(Gfx&, float, float);
};

class Sky {
public:
	void setFog(Gfx&, float);
};

class Sun : public Node {
public:
	char pad1C[0x12D];
	bool visible;
};

extern Map* map;
extern Sky* sky;
extern Sun* sun;

#endif
