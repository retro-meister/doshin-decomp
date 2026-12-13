#include "Kyojin/node.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/txtstream.hpp"

void checkNodeHeaps()
{
	sys->checkHeaps();
}

void Node::remove(Node* n)
{
	if (n->parent != this) {
		sys->getLog(1)->printf("Not Node`s parent");
	}

	Node* c = child;
	Node* prev = 0;
	for (; c; c = c->next) {
		if (c == n) {
			if (prev) {
				prev->next = n->next;
			} else {
				child = n->next;
			}
			break;
		}
		prev = c;
	}
	n->parent = 0;
}

void Node::add(Node* n)
{
	if (n->parent) {
		sys->getLog(1)->printf("Node already has parent");
	}

	n->next = 0;
	n->parent = this;
	Node* c = child;
	if (c) {
		while (c->next) {
			c = c->next;
		}
		c->next = n;
	} else {
		child = n;
	}
}

void Node::initGfx(Gfx& g)
{
	for (Node* c = child; c; c = c->next) {
		c->initGfx(g);
	}
}

void Node::initGfx()
{
	initGfx(sys->getGfx());
}

void Node::draw(Gfx& g)
{
	for (Node* c = child; c; c = c->next) {
		if (!c->hidden) {
			c->draw(g);
		}
	}
}

void Node::update()
{
	for (Node* c = child; c; c = c->next) {
		c->update();
	}
}

void Node::procEvent(int id)
{
	for (Node* c = child; c; c = c->next) {
		c->procEvent(id);
	}
}

void Node::checkMagic()
{
	if (magic != 0x12345678) {
		sys->getLog(1)->printf("Bad Node");
	}
}

Node::~Node()
{
	magic = 0;
}
