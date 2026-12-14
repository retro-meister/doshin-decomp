#ifndef KYOJIN_TREE_HPP
#define KYOJIN_TREE_HPP

#include "Kyojin/object.hpp"

class Tree : public Object {
public:
	Tree(int);
	Vector3 bushPos();
	bool isGenki();

	char pad1CC[0x68];
};

#endif
