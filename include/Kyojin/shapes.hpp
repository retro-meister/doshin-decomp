#ifndef KYOJIN_SHAPES_HPP
#define KYOJIN_SHAPES_HPP

class Shape;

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

class ShapeMgr {
public:
	void init();
	void preLoad();
	void releaseShape(Shape*);
	Shape* getShape(unsigned int);
	void update();
	ShapeFile* findFile(unsigned int);

	ShapeFile* cur;
};

extern ShapeDir dirs[];
extern ShapeFile files[];
extern ShapeMgr shpMgr;

#endif
