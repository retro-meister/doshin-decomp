#ifndef KYOJIN_TOWN_HPP
#define KYOJIN_TOWN_HPP

#include "Kyojin/object.hpp"

class Town : public Object {
public:
	Town(int);
	void allGive(Vector3&, int);
	static void getFlagTypes(int*, int, int, int, int);

	char pad1CC[0x124];
};

extern char* buildTypes;

#endif
