#ifndef KYOJIN_SHAPE_HPP
#define KYOJIN_SHAPE_HPP

#ifdef TARGET_PC
#include "pc_heap.hpp"
#endif

#include "Kyojin/node.hpp"
#include "Kyojin/vector.hpp"

class Material;
class Matrix;

class Shape {
public:
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
	virtual ~Shape() = default;
#endif
	Shape()
	{
		unused = 0;
		material = 0;
		seq = -1;
		flags = 0;
		form = 0;
		refs = 0;
		magic = 0;
	}

	virtual void useAnimFrom(Shape*) {}
	virtual void loadShape(char*, char*, char*) {}
	virtual void doTick() {}
	virtual void setSpeed(float) {}
	virtual void setTime(float) {}
	virtual void setSeq(int) {}
	virtual int numSeq() { return 0; }
#if defined(VERSION_PAL) || defined(TARGET_PC)
	virtual Matrix* getBoneMtx(int) { return 0; }
#else
	virtual Matrix* getBoneMtx(int) {}
#endif
	virtual int numBones() { return 0; }
	virtual int numFrames(int) { return 0; }
	virtual void buildMatrices(Matrix*) {}
	virtual bool hasAnim() { return false; }
	virtual void syncLoad() {}
	virtual bool checkLoad() { return true; }

	void badShape();
	void setFlag1() { flags |= 1; }
	void setFlag2() { flags |= 2; }
	bool isShared() { return refs >= 0; }

	int form;
	int seq;
	int unused;
	Material* material;
	int flags;
	int refs;
	int magic;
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
