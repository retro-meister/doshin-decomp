#ifndef KYOJIN_TOWN_HPP
#define KYOJIN_TOWN_HPP

#include "Kyojin/object.hpp"

class Town : public Object {
public:
	Town(int);
	void allGive(Vector3&, int);
};

extern char* buildTypes;

#endif
