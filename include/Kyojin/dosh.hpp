#ifndef KYOJIN_DOSH_HPP
#define KYOJIN_DOSH_HPP

#include "Kyojin/biped.hpp"

class Doshin : public Biped {
public:
	Doshin();
	char pad26C[0xCC];
	bool angry;
	char pad339[0xF];
	int birdFlightMode;
	int helpingBirds;
	char pad350[0x30];
	Vector3 birdHelpPos;
	char pad38C[0x4C];
};

extern Doshin* dosh;

#endif
