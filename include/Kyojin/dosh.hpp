#ifndef KYOJIN_DOSH_HPP
#define KYOJIN_DOSH_HPP

#include "Kyojin/object.hpp"

class Doshin : public Object {
public:
	char padFC[0x16c];
	Object* heldObj;
};

extern Doshin* dosh;

#endif
