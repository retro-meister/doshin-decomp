#ifndef KYOJIN_TOWN_HPP
#define KYOJIN_TOWN_HPP

#include "Kyojin/object.hpp"
#include "Kyojin/map.hpp"

class Town : public Object {
public:
	Town(int);
	void allGive(Vector3&, int);
	static void getFlagTypes(int*, int, int, int, int);

	void forceDisaster(int);

	char pad1CC[0x78];
	int fields;
	int humans;
	int walls;
	int stages[4];
	int _260;
	int stage1Goal;
	char pad268[0xc];
	int flowers;
	int birds;
	int trees;
	int cattle;
	int population[4];
	int _294;
	MapStat terrain;
	int love;
	int _2C4;
	int buildType;
	int _2CC;
	int loveChange;
	char pad2D4[4];
	int _2D8;
	int updateTime;
	char pad2E0[0x10];
};

extern char* buildTypes;
extern char* stage4Types;

#endif
