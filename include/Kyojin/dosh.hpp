#ifndef KYOJIN_DOSH_HPP
#define KYOJIN_DOSH_HPP

#include "Kyojin/biped.hpp"

class Doshin : public Biped {
public:
	Doshin();
	char pad268[0xD0];
	bool angry;
};

extern Doshin* dosh;

#endif
