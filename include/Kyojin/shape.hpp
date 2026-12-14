#ifndef KYOJIN_SHAPE_HPP
#define KYOJIN_SHAPE_HPP

class Matrix;

class Shape {
public:
	virtual void useAnimFrom(Shape*);
	virtual void loadShape(char*, char*, char*);
	virtual void doTick();
	virtual void setSpeed(float);
	virtual void setTime(float);
	virtual void setSeq(int);
	virtual int numSeq();
	virtual Matrix* getBoneMtx(int);
	virtual int numBones();
	virtual int numFrames(int);
	virtual void buildMatrices(Matrix*);
	virtual bool hasAnim();
	virtual void syncLoad();
	virtual bool checkLoad();

	static void badShape();
};

#endif
