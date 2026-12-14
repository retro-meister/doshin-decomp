#ifndef KYOJIN_TOWN_HPP
#define KYOJIN_TOWN_HPP

#include "Kyojin/object.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/stateanim.hpp"

class WorkPlace;
class StarSpiral;
struct BuildDef;

class Town : public Object {
public:
	Town(int);
	virtual ~Town() {}
	virtual void update();
	virtual void load(Stream*);
	virtual void save(Stream*);

	void give(int);
	WorkPlace* findConstruction();
	WorkPlace* createWorkplace(int, float, float);
	int numObjects(char*, float);
	void allGive(Vector3&, int);
	bool isHate();
	int maxWalls();
	bool allBuilt();
	bool buildMonument();
	void forceDisaster(int);
	void checkFire();
	void checkNorty();
	Colour getFlagColour(int);
	static void getFlagTypes(int*, int, int, int, int);
	void updateFlags();

	Light light;
	float _240;
	int fields;
	int humans;
	int walls;
	int stages[4];
	int _260;
	int stage1Goal;
	int _268;
	int _26C;
	int _270;
	int flowers;
	int birds;
	int trees;
	int cattle;
	int population[4];
	bool _294;
	bool _295;
	bool _296;
	MapStat terrain;
	int love;
	float buildRadius;
	int buildType;
	bool level;
	int loveChange;
	int flagType;
	int _2D8;
	int updateTime;
	Object* flagObjects[4];
};

class WorkPlace : public Object {
public:
	WorkPlace(int);
	virtual ~WorkPlace() {}
	virtual void update();
	virtual void procEvent(int);
	virtual float applyForce(Vector3, Object*);
	virtual void moveTo(Vector3&);
	virtual void drawShape(Gfx&, Material*);
	virtual bool pickup();
	virtual void hitGround();
	virtual void load(Stream*);
	virtual void save(Stream*);
	virtual void buildChange();

	bool destroy(bool, bool, bool);
	bool isBuilt();
	void calcBuildNum(bool);
	void checkObstruction();

	int maxWorkers;
	int _1D0;
	int _1D4;
	int _1D8;
	int buildTime;
	int buildNum;
	BuildDef* def;
	StateAnimator<WorkPlace> stateAnim;
	int _218;
	unsigned int townId;
	bool level;
	int _224;
	bool _228;
	int _22C;
	Shape* buildShapes[6];
	char pad248[8];
	bool _250;
	bool obstructed;
	int smoke;
	bool hasSmoke;
	Vector3 smokePos;
	int progress;
	int _26C;
};

class Monument : public WorkPlace {
public:
	Monument(int);
	virtual ~Monument() {}
	virtual void procEvent(int);
	virtual void load(Stream*);
	virtual void save(Stream*);
	virtual void buildChange();

	int monumentType;
};

class Rocket : public Monument {
public:
	Rocket();
	virtual ~Rocket() {}
	virtual void update();

	int timer;
};

class GiftBox : public Object {
public:
	GiftBox(unsigned int);
	virtual ~GiftBox() {}
	virtual void update();
	virtual float applyForce(Vector3, Object*);
};

class GrudgeFlower : public Object {
public:
	GrudgeFlower(int);
	virtual ~GrudgeFlower() {}
	virtual void update();
	virtual void procEvent(int);

	int timer;
};

class Flower : public Object {
public:
	Flower(int);
	virtual ~Flower() {}
	virtual void update();
	virtual bool pickup();
	virtual void load(Stream*);
	virtual void save(Stream*);

	void startPower(Town*);

	int state;
	int timer;
	StarSpiral* spiral;
	Vector3 startPos;
	int offGrassTime;
};

extern char* stage1Types;
extern char* stage2Types;
extern char* stage3Types;
extern char* stage4Types;
extern char* buildTypes;
extern char* boxTypes;
extern char* fieldTypes;
extern char* disTypes;
extern char* treeTypes;
extern char* rockTypes;
extern char* humanTypes;

extern unsigned int monumentsLove[];
extern unsigned int monumentsHate[];
extern int monumentOrder2[];
extern unsigned int treeStageTypes[][6];

#endif
