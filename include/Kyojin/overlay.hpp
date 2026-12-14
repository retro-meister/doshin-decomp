#ifndef KYOJIN_OVERLAY_HPP
#define KYOJIN_OVERLAY_HPP

#include "Kyojin/node.hpp"

class Overlay : public Node {
public:
	Overlay(char* title) { name = title; }
	virtual ~Overlay() {}
	virtual void draw(Gfx&);
	virtual void switched();

	char* name;
};

#endif
