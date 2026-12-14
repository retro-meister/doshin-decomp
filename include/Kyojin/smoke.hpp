#ifndef KYOJIN_SMOKE_HPP
#define KYOJIN_SMOKE_HPP

#include "Kyojin/material.hpp"

class SmokeMgr {
public:
	char pad0[0x583C];
	Material mat;
};

extern SmokeMgr* smokeMgr;

#endif
