#ifndef KYOJIN_DOSH_HPP
#define KYOJIN_DOSH_HPP

#include "Kyojin/biped.hpp"

class Doshin : public Biped {
public:
	Doshin();
	Object* heldObj;
	char pad26C[0xCC];
	bool angry;
};

extern Doshin* dosh;

#endif
