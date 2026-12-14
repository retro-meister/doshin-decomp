#ifndef KYOJIN_TREE_HPP
#define KYOJIN_TREE_HPP

#include "Kyojin/object.hpp"
#include "Kyojin/stateanim.hpp"

class Tree : public Object {
public:
	Tree(int);
	virtual ~Tree() {}
	virtual void update();
	virtual void procEvent(int);
	virtual void genMatrix();
	virtual float applyForce(Vector3, Object*);
	virtual void applyTorque(Vector3, Object*);
	virtual void printInfo();
	virtual void kill();
	virtual bool pickup();
	virtual void load(Stream*);
	virtual void save(Stream*);

	void s_pickup();
	void s_waitDrop();
	void s_drop();
	void s_die();
	void s_nextStage();
	void s_toStage();
	void s_contStage();
	void s_startStage();
	void s_waitStage();

	Vector3 bushPos();
	bool isGenki();
	void checkParadise();
	void resetLife();
	void age();
	void shakeLeaves();

	int stage;
	float life;
	Quaternion rotation;
	Vector3 torque;
	int species;
	int growth;
	int grassRadius;
	int vertex;
	bool canPickUp;
	bool dying;
	bool checkTrees;
	StateAnimator<Tree> stateAnim;
};

#endif
