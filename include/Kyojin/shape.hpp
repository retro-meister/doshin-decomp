#ifndef KYOJIN_SHAPE_HPP
#define KYOJIN_SHAPE_HPP

#include "Kyojin/node.hpp"
#include "Kyojin/vector.hpp"

class Material;
class Matrix;

class Shape {
public:
	virtual void useAnimFrom(Shape*) {}
	virtual void loadShape(char*, char*, char*) {}
	virtual void doTick() {}
	virtual void setSpeed(float) {}
	virtual void setTime(float) {}
	virtual void setSeq(int) {}
	virtual int numSeq() { return 0; }
	virtual Matrix* getBoneMtx(int) { return 0; }
	virtual int numBones() { return 0; }
	virtual int numFrames(int) { return 0; }
	virtual void buildMatrices(Matrix*) {}
	virtual bool hasAnim() { return false; }
	virtual void syncLoad() {}
	virtual bool checkLoad() { return true; }

	static void badShape();
	void setFlag1() { flags |= 1; }
	void setFlag2() { flags |= 2; }
	bool isShared() { return refs >= 0; }

	int pad4[3];
	Material* material;
	int flags;
	int refs;
};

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
