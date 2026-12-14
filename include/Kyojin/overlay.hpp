#ifndef KYOJIN_OVERLAY_HPP
#define KYOJIN_OVERLAY_HPP

#include "Kyojin/gfx.hpp"
#include "Kyojin/node.hpp"

class Overlay : public Node {
public:
	Overlay(char* title) { name = title; }
	virtual ~Overlay() {}
	virtual void draw(Gfx& gfx)
	{
		int x = 10;
		int y = 20;
		gfx.useMaterial(gfx.material);
		gfx.drawString(name, x, y);
	}
	virtual void switched() {}

	char* name;
};

#endif
