#ifndef KYOJIN_WATER_HPP
#define KYOJIN_WATER_HPP

#include "Kyojin/node.hpp"

class Water : public Node {
public:
	char pad1C[0x4];
	float level;
};

extern Water* water;

#endif
