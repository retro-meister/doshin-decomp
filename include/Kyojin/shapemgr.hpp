#ifndef KYOJIN_SHAPEMGR_HPP
#define KYOJIN_SHAPEMGR_HPP

class Shape;
struct ShapeFile;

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

extern ShapeMgr shpMgr;

#endif
