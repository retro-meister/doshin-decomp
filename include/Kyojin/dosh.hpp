#ifndef KYOJIN_DOSH_HPP
#define KYOJIN_DOSH_HPP

#include "Kyojin/biped.hpp"

class Doshin : public Biped {
public:
	void updateStats(class Stats*);
	bool slowTime();
	Doshin();
	bool give(Vector2&, int, float);
	char pad26C[0xCC];
	bool angry;
	char pad339[0xF];
	int birdFlightMode;
	int helpingBirds;
	char pad350[0x20];
	int _370;
	char pad374[0xC];
	Vector3 birdHelpPos;
	char pad38C[0x48];
	class DoshShock* shock;
};

extern Doshin* dosh;

#endif
