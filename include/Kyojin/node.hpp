#ifndef KYOJIN_NODE_HPP
#define KYOJIN_NODE_HPP

#ifdef TARGET_PC
#include "pc_heap.hpp"
#endif

class Gfx;

enum ObjectEvent {
	EVT_DAY_START = 1,
	EVT_DAY_END = 2,
	EVT_FIRE = 3,
	EVT_SAVE = 4,
	EVT_TREE_DIE = 6,
	EVT_MONUMENT_SHOWN = 7,
	EVT_EARTHQUAKE = 8,
};

class Node {
public:
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
#endif
	Node()
	{
		next = parent = child = 0;
		refs = 0;
		hidden = false;
		magic = 0x12345678;
	}

	virtual ~Node();
	virtual void update();
	virtual void initGfx(Gfx& g);
	virtual void draw(Gfx& g);
	virtual void procEvent(int id);

	void checkMagic();
	void initGfx();
	void add(Node* n);
	void remove(Node* n);

	Node* next;
	Node* parent;
	Node* child;
	int refs;
#ifdef TARGET_PC
	int magic;
#else
	long magic;
#endif
	bool hidden;
};

#endif
