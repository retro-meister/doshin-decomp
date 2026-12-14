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
		gfx.useMaterial(gfx.material);
		gfx.drawString(name, 10, 20);
	}
	virtual void switched() {}

	char* name;
};

#endif
