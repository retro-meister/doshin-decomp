#ifndef KYOJIN_SHAPES_HPP
#define KYOJIN_SHAPES_HPP

#include "Kyojin/shapemgr.hpp"

struct ShapeDir {
	unsigned int id;
	char* name;
};

struct ShapeFile {
	int flags;
	unsigned int id;
	unsigned int dir;
	char* name;
	unsigned int animFrom;
	Shape* shape;
};

extern ShapeDir dirs[];
extern ShapeFile files[];

#endif
