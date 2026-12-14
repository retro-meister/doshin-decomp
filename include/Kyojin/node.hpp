#ifndef KYOJIN_NODE_HPP
#define KYOJIN_NODE_HPP

class Gfx;

class Node {
public:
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
