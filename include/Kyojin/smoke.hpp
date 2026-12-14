#ifndef KYOJIN_SMOKE_HPP
#define KYOJIN_SMOKE_HPP

#include "Kyojin/material.hpp"
#include "Kyojin/vector.hpp"

class SmokeMgr {
public:
	int add(Vector3&, int, int);
	void set(int, Vector3&);
	void stop(int);
	bool isActive(int);
	char pad0[0x583C];
	Material mat;
	char pad58A4[0x68];
};

extern SmokeMgr* smokeMgr;

#endif
