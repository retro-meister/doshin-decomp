#ifndef KYOJIN_SHAPE_HPP
#define KYOJIN_SHAPE_HPP

#include "Kyojin/node.hpp"
#include "Kyojin/vector.hpp"

class Shape;

class ShapeMgr {
public:
	Shape* getShape(unsigned int);
};

extern ShapeMgr shpMgr;

class ShapeNode : public Node {
public:
	ShapeNode(unsigned int);
	virtual ~ShapeNode() {}
	virtual void draw(Gfx&);
	void drawAt(Gfx&, Vector3, float, float);

	Shape* shape;
	float rotation;
	Vector3 position;
};

#endif
