#include <math.h>
#include <stdlib.h>
#include "Kyojin/tree.hpp"
#include "Kyojin/town.hpp"
#include "Kyojin/disaster.hpp"
#include "Kyojin/dosh.hpp"
#include "Kyojin/effect.hpp"
#include "Kyojin/flock.hpp"
#include "Kyojin/game.hpp"
#include "Kyojin/hud.hpp"
#include "Kyojin/human.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/norty.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/shapemgr.hpp"
#include "Kyojin/smoke.hpp"
#include "Kyojin/sodoru.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/txtstream.hpp"
#include "Kyojin/water.hpp"


char* stage1Types = "hou*";
char* stage2Types = "far*|mil*|mar*";
char* stage3Types = "tem*|gun*|tow*";
char* stage4Types = "mem*|Mem*";
char* buildTypes = "hou*|fie*|fil*|far*|mil*|mar*|tem*|gun*|tow*|wal*|mem*|Mem*";
char* boxTypes = "box*";
char* hasboxTypes = "hou*|mem*|Mem*";
char* wallTypes = "wal*";
char* fieldTypes = "fie*|fil*";
char* breakTypes = "hou*|gun*|mem*|Mem*|mil*|tem*|tow*";
char* flowerTypes = "flo2";
char* disTypes = "dis*|nou*";
char* treeTypes = "tr**";
char* rockTypes = "rok*";
char* humanTypes = "man*|wom*";
char* cattleTypes = "anm*";

static int newTreeList[] = {
	'tr10', 'tr20', 'tr30', 'tr40',
};

int flagCols[][4] = {
	{0, 0, 0, 0},
	{0, 0, 0, 0},
	{1, 1, 1, 1},
	{0, 0, 1, 1},
	{2, 2, 2, 2},
	{0, 0, 2, 2},
	{1, 1, 2, 2},
	{0, 0, 1, 2},
	{3, 3, 3, 3},
	{3, 3, 0, 0},
	{3, 3, 1, 1},
	{3, 3, 0, 1},
	{3, 3, 2, 2},
	{3, 3, 2, 0},
	{3, 3, 2, 1},
	{3, 2, 1, 0},
};

unsigned int flagShps[] = {
	'fla1', 'fla2', 'fla3', 'fla4',
};

unsigned int monumentsLove[] = {
	'mem0', 'mem1', 'mem2', 'mem3', 'mem4', 'mem5', 'mem6', 'mem7', 'mem8',
	'mem9', 'memA', 'memB', 'memC', 'memD', 'memE', 'memF', 'memS', 'memR',
};

unsigned int monumentsHate[] = {
	'Mem0', 'Mem1', 'Mem2', 'Mem3', 'Mem4', 'Mem5', 'Mem6', 'Mem7', 'Mem8',
	'Mem9', 'MemA', 'MemB', 'MemC', 'MemD', 'MemE', 'MemF', 'MemS', 'MemR',
};

int monumentOrder[] = {
	0, 1, 4, 7, 2, 5, 9, 12, 3, 6, 10, 13, 8, 11, 14, 15, 16,
};

int monumentOrder2[] = {
	0, 1, 4, 8, 2, 5, 9, 3, 12, 6, 10, 13, 7, 11, 14, 15, 16,
};

int townMusic[] = {
	3, 4, 5, 6, 8, 3, 4, 5, 6, 8, 3, 4, 5, 6, 8, 7,
};

int cycleShapes[][10] = {
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{1, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{2, 0, 1, 0, 0, 0, 0, 0, 0, 0},
	{3, 0, 1, 2, 0, 0, 0, 0, 0, 0},
	{4, 0, 1, 2, 3, 0, 0, 0, 0, 0},
	{5, 0, 1, 2, 3, 4, 0, 0, 0, 0},
	{4, 0, 1, 2, 4, 0, 0, 0, 0, 0},
	{3, 0, 1, 4, 0, 0, 0, 0, 0, 0},
	{2, 0, 4, 0, 0, 0, 0, 0, 0, 0},
	{1, 4, 0, 0, 0, 0, 0, 0, 0, 0},
};

struct BuildDef {
	int stage;
	unsigned int shapes[6];
};

BuildDef buildDefs[] = {
	{0, {'bil1', 'bil2', 'bil3', 'bil3', 'hou0', 5}},
	{0, {'bil1', 'bil2', 'bil3', 'bil3', 'hou1', 5}},
	{0, {'bil1', 'bil2', 'bil3', 'bil3', 'hou6', 5}},
	{0, {'bil1', 'bil2', 'bil3', 'bil3', 'hou7', 5}},
	{0, {'bil1', 'bil2', 'bil3', 'bil3', 'hou2', 9}},
	{0, {'bil1', 'bil2', 'bil3', 'bil3', 'hou3', 9}},
	{0, {'bil1', 'bil2', 'bil3', 'bil3', 'hou4', 5}},
	{0, {'bil1', 'bil2', 'bil3', 'bil3', 'hou5', 5}},
	{0, {'fil4', 'fil4', 'fil4', 'fil4', 'fil3', 0}},
	{0, {'fil4', 'fil4', 'fil4', 'fil4', 'fil3', 0}},
	{0, {'fil2', 'fil2', 'fil2', 'fil2', 'fil1', 0}},
	{0, {'fil6', 'fil6', 'fil6', 'fil6', 'fie5', 0}},
	{0, {'fil8', 'fil8', 'fil8', 'fil8', 'fie7', 0}},
	{0, {'fie2', 'fie2', 'fie2', 'fie2', 'fie1', 0}},
	{0, {'fie4', 'fie4', 'fie4', 'fie4', 'fie3', 0}},
	{1, {'bil4', 'bil5', 'bil6', 'bil7', 'far2', 6}},
	{1, {'bil4', 'bil5', 'bil6', 'bil7', 'far1', 6}},
	{1, {'bil4', 'bil5', 'bil6', 'bil7', 'mil1', 6}},
	{1, {'bil4', 'bil5', 'bil6', 'bil7', 'mil2', 6}},
	{1, {'bil4', 'bil5', 'bil6', 'bil7', 'mar1', 6}},
	{1, {'bil4', 'bil5', 'bil6', 'bil7', 'mar3', 6}},
	{1, {'bil4', 'bil5', 'bil6', 'bil7', 'mar4', 6}},
	{1, {'bil4', 'bil5', 'bil6', 'bil7', 'mar2', 6}},
	{2, {'bil4', 'bil5', 'bil6', 'bil7', 'tem3', 10}},
	{2, {'bil4', 'bil5', 'bil6', 'bil7', 'tem1', 6}},
	{2, {'bil4', 'bil5', 'bil6', 'bil7', 'tem2', 10}},
	{2, {'bil4', 'bil5', 'bil6', 'bil7', 'tem4', 6}},
	{2, {'bil8', 'bil9', 'bilA', 'bilB', 'tow1', 10}},
	{2, {'bil8', 'bil9', 'bilA', 'bilB', 'tow2', 10}},
	{2, {'bil8', 'bil9', 'bilA', 'bilB', 'gun2', 10}},
	{2, {'bil8', 'bil9', 'bilA', 'bilB', 'gun1', 10}},
	{1, {'wal1', 'wal1', 'wal1', 'wal1', 'wal1', 5}},
	{1, {'wal2', 'wal2', 'wal2', 'wal2', 'wal2', 5}},
	{1, {'wal4', 'wal4', 'wal4', 'wal4', 'wal4', 5}},
	{3, {'con5', 'con6', 'con7', 'con8', 'mem0', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'mem1', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'mem2', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'mem3', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'mem4', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'mem5', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'mem6', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'mem7', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'mem8', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'mem9', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'memA', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'memB', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'memC', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'memD', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'memE', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'memF', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'memS', 10}},
	{3, {'con5', 'con6', 'con7', 'con8', 'memR', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'Mem0', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'Mem1', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'Mem2', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'Mem3', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'Mem4', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'Mem5', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'Mem6', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'Mem7', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'Mem8', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'Mem9', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'MemA', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'MemB', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'MemC', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'MemD', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'MemE', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'MemF', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'MemS', 10}},
	{3, {'con9', 'conA', 'conB', 'conC', 'MemR', 10}},
	{0, {0, 0, 0, 0, 0, 0}},
};

struct SmokeDef {
	unsigned int type;
	float x, y, z;
};

SmokeDef objSmoke[] = {
	{'hou2', 90.0f, 210.0f, 30.0f},
	{'hou3', 70.0f, 130.0f, 0.0f},
	{0, 0.0f, 0.0f, 0.0f},
};

float flagPos[][2] = {
	{-300.0f, 300.0f},
	{300.0f, 300.0f},
	{-300.0f, -300.0f},
	{300.0f, -300.0f},
};

float flagRot[] = {
	-0.785398185f, 0.785398185f, 3.92699075f, 2.3561945f,
};

#ifdef TARGET_PC
void Vector3::set(float fx, float fy, float fz)
#else
inline void Vector3::set(float fx, float fy, float fz)
#endif
{
	x = fx;
	y = fy;
	z = fz;
}

static inline void applyTreeStage(Tree* tree)
{
	int index = tree->stage;
	map->copyObjectParms(tree, treeStageTypes[tree->species][index]);
}

Tree::Tree(int t) : Object(t), stateAnim(this)
{
	flags2 = 1;
	radius = 500.0f;
	stage = (t & 255) - '1';
	bool sprout = false;
	if (stage < 0) {
		stage = 0;
		sprout = true;
	}
	if (stage > 4) {
		sys->getLog(1)->printf("Bad tree");
	}
	int speciesCode = (t >> 8) & 255;
	switch (speciesCode) {
	case 'e':
		species = 0;
		break;
	case '1':
		species = 0;
		break;
	case '2':
		species = 1;
		break;
	case '3':
		species = 2;
		break;
	case '4':
		species = 3;
		break;
	default:
		sys->getLog(1)->printf("Bad tree type");
	}
	dying = false;
	setShape(0, false);
	anim = &stateAnim;
	friction = 1.0f;
	rotation.x = 0.0f;
	rotation.y = 0.0f;
	rotation.z = 0.0f;
	rotation.w = 1.0f;
	torque.set(0.0f, 0.0f, 0.0f);
	resetLife();
	if (sprout) {
		growth = 0;
		applyTreeStage(this);
		stateAnim.setState(&Tree::s_toStage);
	} else {
		growth = 40;
		stateAnim.setState(&Tree::s_contStage);
	}
	grassRadius = 0;
	vertex = 0;
	canPickUp = false;
	checkTrees = false;
}

unsigned int treeAnims[][6] = {
	{'tre1', 'tre2', 'tre7', 'tre3', 'tre4', 0},
	{'tr21', 'tr22', 'tr27', 'tr23', 'tr24', 0},
	{'tr31', 'tr32', 'tr37', 'tr33', 'tr34', 0},
	{'tr41', 'tr42', 'tr47', 'tr43', 'tr44', 0},
};

unsigned int treeShps[][5] = {
	{'tre5', 'tre6', 'tre7', 'tre8', 0},
	{'tr25', 'tr26', 'tr27', 'tr28', 0},
	{'tr35', 'tr36', 'tr37', 'tr38', 0},
	{'tr45', 'tr46', 'tr47', 'tr48', 0},
};

unsigned int treeStageTypes[][6] = {
	{'tr11', 'tr12', 'tr13', 'tr14', 'tr14', 0},
	{'tr21', 'tr22', 'tr23', 'tr24', 'tr24', 0},
	{'tr31', 'tr32', 'tr33', 'tr34', 'tr34', 0},
	{'tr41', 'tr42', 'tr43', 'tr44', 'tr44', 0},
};

static inline void setLength(Vector3& v, float length)
{
	v.normalize();
	v.scale(length);
}

static inline void limitLength(Vector3& v, float maxLength)
{
	float size = v.length();
	if (size > maxLength) {
		setLength(v, maxLength);
	}
}

void Tree::applyTorque(Vector3 force, Object*)
{
	float mag = force.length();
	if (mag > 0.001) {
		Vector3 axis;
		Vector3 dir = force;
		dir.normalize();
		Vector3 up(0.0f, 1.0f, 0.0f);
		PSVECCrossProduct(&dir, &up, &axis);
		if (mag > 10.0f) {
			mag = 10.0f;
		}
		axis.scale(0.001 * -mag);
		torque += axis;
#ifdef VERSION_PAL
		limitLength(torque, 0.25f);
#endif
	}
}

void Tree::procEvent(int event)
{
	switch (event) {
	case EVT_FIRE:
		if (!dying) {
			procEvent(EVT_TREE_DIE);
			smokeMgr->add(pos, 20, 3);
		}
		break;
	case EVT_TREE_DIE:
		if (stage < 2) {
			stage = 2;
		}
		life = rand() & 63;
		dying = true;
		stateAnim.setState(&Tree::s_contStage);
		flags &= ~OBJ_SAVED;
		break;
	}
}

float Tree::applyForce(Vector3 force, Object* obj)
{
	if (!(pos.y - groundY < 10.0f) || force.y > 1.0f) {
		if (obj->isType('dos1')) {
			checkTrees = true;
		}
		Object::applyForce(force, obj);
	}
	float totalMass = viewDist + obj->viewDist;
	float ratio = obj->viewDist / totalMass;
	force.scale(ratio);
	limitLength(force, 5.0f);
	applyTorque(force, obj);
	return 0.0f;
}

static inline void rotateTree(Matrix& m, Quaternion& q)
{
	Matrix tmp;
	PSMTXQuat(tmp.m, &q);
	PSMTXConcat(m.m, tmp.m, m.m);
}

void Tree::genMatrix()
{
	mtx.identity();
	mtx.translate(pos);
	rotateTree(mtx, rotation);
	mtx.rotate('y', rotY);
	mtx.rotate('x', -1.5705f);
	mtx.scale(scale);
}

void Tree::s_pickup()
{
	effMgr->add(2, pos, 1.0f, 0);
	sndMgr->playFX(124, false, this);
	stateAnim.setState(&Tree::s_waitDrop);
}

inline void Tree::shakeLeaves()
{
	if (!(rand() & 31)) {
		Vector3 p = bushPos();
		if (p.y > 0.0f && stage >= 0 && stage < 2) {
			effMgr->add(14, p, 1.0f, 0);
		}
	}
}

void Tree::s_waitDrop()
{
	shakeLeaves();
	if (!held && onGround) {
		stateAnim.setState(&Tree::s_drop);
		for (int i = 0; i < 10; i++) {
			shakeLeaves();
		}
		checkTrees = true;
	}
}

void Tree::s_drop()
{
	Vector3 p = pos;
	p.y = groundY;
	effMgr->update(1, p, 0, 1.0f);
	sndMgr->playFX(123, false, this);
	stateAnim.setState(&Tree::s_waitStage);
}

void Tree::s_die()
{
	stage = -1;
}

void Tree::s_nextStage()
{
	stage++;
	applyTreeStage(this);
	resetLife();
	if (stage >= 4) {
		flags &= ~OBJ_SAVED;
		life = 1.0f;
	}
	if (stage == 5) {
		stateAnim.setState(&Tree::s_die);
	} else {
		stateAnim.setState(&Tree::s_toStage);
	}
}

void Tree::s_toStage()
{
	if (setShape(treeAnims[species][stage], true)) {
		stateAnim.play(0, 0.15f);
		stateAnim.setNext(&Tree::s_startStage);
	}
}

void Tree::resetLife()
{
	life = 162000.0 + 18000.0 * (2.0 * ((rand() & 255) / 256.0f - 0.5));
	if (dying) {
		life = rand() & 63;
	}
}

static inline bool setTreeShape(Tree* tree, bool wait)
{
	bool ok = tree->setShape(treeShps[tree->species][tree->stage], wait);
	return ok;
}

void Tree::s_contStage()
{
	applyTreeStage(this);
	setTreeShape(this, false);
	stateAnim.setState(&Tree::s_waitStage);
}

void Tree::s_startStage()
{
	stateAnim.stopAnim();
	if (setTreeShape(this, true)) {
		stateAnim.setState(&Tree::s_waitStage);
	}
}

inline void Tree::age()
{
	if (pos.y > 1000.0f) {
		life -= 2.0;
	} else if (pos.y < 200.0f) {
		life -= 0.25;
	} else {
		life -= 1.0;
	}
}

void Tree::s_waitStage()
{
	canPickUp = true;
	if (life < 1.0f) {
		if (!held) {
			stateAnim.setState(&Tree::s_nextStage);
			canPickUp = false;
		}
	} else {
		age();
	}
}

void Tree::printInfo()
{
	Object::printInfo();
	sys->getLog(0)->printf("  Stage=%d  Life=%2.1f min\n", stage, life / 3600.0f);
}

bool Tree::pickup()
{
	if (canPickUp && isGenki()) {
		stateAnim.setState(&Tree::s_pickup);
		return true;
	}
	return false;
}

static inline void newTree(float x, float z)
{
	if (map->createObject(newTreeList[rand() & 3], x, z)) {
		stats->add(STAT_NEWTREES, 1);
	}
}

static inline void treeOffset(Vector2& offset, float angle, float distance)
{
	float sine = sinf(angle);
	float cosine = cosf(angle);
	float dirX = -sine;
	offset.x = distance * dirX;
	offset.y = distance * cosine;
}

void Tree::checkParadise()
{
	Vector3 center = pos;
	Vector2 offset;
	Object* found[32];
	int count = objMgr->findClosest(center, 1300.0f, treeTypes, found, 32);
	int close = 0;
	for (int i = 0; i < count; i++) {
		if (distFrom(found[i]) < 1000.0f) {
			close++;
		}
	}
	if (close >= 7) {
		for (int i = 0; i < count; i++) {
			if (((Tree*)found[i])->dying) {
				return;
			}
		}
		center.x = 0.0f;
		center.y = 0.0f;
		center.z = 0.0f;
		for (int i = 0; i < 7; i++) {
			center += found[i]->pos;
		}
		center.scale(1.0f / 7.0f);
		float angle = 0.0f;
		treeOffset(offset, 0.0f, 500.0f);
		newTree(center.x + offset.x, center.z + offset.y);
		angle += 0.6283185307179586;
		for (int i = 0; i < count; i++) {
			Tree* tree = (Tree*)found[i];
			if (!tree->dying) {
				tree->procEvent(EVT_TREE_DIE);
				effMgr->add(2, tree->pos, 1.0f, 0);
				sndMgr->playFX(124, false, this);
			}
			if (i <= 7) {
				treeOffset(offset, angle, 1000.0f);
				newTree(center.x + offset.x, center.z + offset.y);
				angle += 0.7853981633974483;
			}
		}
		Object* flower = map->createObject('flo2', center.x, center.z);
		if (flower) {
			effMgr->add(3, flower->pos, 1.0f, 0);
			Sodoru::trigger(36);
			sndMgr->playFX(125, false, 0);
		}
	}
}

void Tree::load(Stream* s)
{
	int tag;
	while ((tag = s->readInt()) != 0) {
		switch (tag) {
		case 'FLOR':
			checkTrees = true;
			break;
		case 'STGE':
			stage = s->readInt();
			life = s->readFloat();
			break;
		}
	}
	stateAnim.setState(&Tree::s_contStage);
}

void Tree::save(Stream* s)
{
	s->writeInt('STGE');
	s->writeInt(stage);
	s->writeFloat(life);
	if (held || !onGround) {
		s->writeInt('FLOR');
	}
	s->writeInt(0);
}

bool Tree::isGenki()
{
	return (stage >= 0 && stage < 4) && !dying;
}

static inline void setAxis(Vector3& axis, float x, float y, float z)
{
	axis.set(x, y, z);
}

static inline void getAxis(Vector3& axis, Quaternion& q)
{
	setAxis(axis, q.x, q.y, q.z);
}

static inline void rotationAxis(Vector3& axis, Quaternion& q)
{
	getAxis(axis, q);
}

static inline bool isRooted(Tree* tree)
{
	return tree->pos.y - tree->groundY < 10.0f && tree->isGenki();
}

static inline bool isGrowing(Tree* tree)
{
	return isRooted(tree) && !tree->held;
}

static inline void turnTree(Quaternion& rotation, Vector3& axis, float mag)
{
	Quaternion q;
	C_QUATRotAxisRad(&q, &axis, mag);
	PSQUATMultiply(&q, &rotation, &rotation);
}

void Tree::update()
{
	if (life > 1.0f && !blockActive && onGround && !held) {
		age();
		return;
	}
	anim->update();
	if (dist < 5000.0f || !onGround || held) {
		if (checkTrees) {
			checkParadise();
			checkTrees = false;
		}
		float mag = torque.length();
		if (mag > 0.0f) {
			turnTree(rotation, torque, mag);
			torque.scale(0.95f);
			if (mag > 0.01) {
				shakeLeaves();
			}
		}
		Quaternion up;
		Vector3 axis;
		Vector3 reverse;
		bool airborne;
		up.x = 0.0f;
		up.y = 0.0f;
		up.z = 0.0f;
		up.w = 1.0f;
		float dot = PSQUATDotProduct(&rotation, &up);
		if (dot > 0.0f && dot < 1.0f) {
			float strength = 1.0f / dot;
			Vector3 temp;
			rotationAxis(temp, rotation);
			axis = temp;
			axis.scale(0.02 * -strength);
			torque += axis;
		}
		airborne = !onGround;
		if (airborne || !isGenki()) {
			reverse = vel;
			reverse.scale(-1.0f);
			applyTorque(reverse, this);
		} else {
			vel.x = 0.0f;
			vel.y = 0.0f;
			vel.z = 0.0f;
		}
		Object::update();
	}
	if (isGrowing(this)) {
		if (growth < 40) {
			growth++;
		}
	} else if (growth) {
		growth--;
	}
	int v = map->getVertex(pos.x, pos.z);
	int r = growth / 8;
	if (v != vertex || r != grassRadius) {
		int oldRadius = grassRadius;
		if (vertex != 0 && oldRadius != 0) {
			map->colourVertex(vertex, oldRadius, -8, 0);
		}
		if (v && r) {
			map->colourVertex(v, r, 8, 0);
		}
		grassRadius = r;
		vertex = v;
	}
	if (stage < 0) {
		stateAnim.stop();
		kill();
		flags &= ~OBJ_ACTIVE;
	}
}

Vector3 Tree::bushPos()
{
	Vector3 p;
	p.set(0.0f, 0.0f, coll[0].height / scale);
	PSMTXMultVec(mtx.m, &p, &p);
	return p;
}

void Tree::kill()
{
	if (!held) {
		Object::kill();
	}
}

Town::Town(int t) : Object(t)
{
	viewDist = 10000.0f;
	collisionMask = 0;
	friction = 1.0f;
	collRadius = 0.0f;
	buildRadius = 500.0f;
	type = t;
	walls = 0;
	stages[0] = 0;
	stages[1] = 0;
	stages[2] = 0;
	stages[3] = 0;
	monumentSites = 0;
	hateMonuments = 0;
	loveMonuments = 0;
	defaultMonuments = 0;
	trees = 0;
	flowers = 0;
	birds = 0;
	cattle = 0;
	fields = 0;
	humans = 0;
	stage1Goal = 4;
	statsCurrent = false;
	forceRefresh = true;
	loveChange = 0;
	love = 0;
	buildType = 1;
	updateTime = rand() & 63;
	unused240 = 0.0f;
	population[0] = 0;
	population[1] = 0;
	population[2] = 0;
	population[3] = 0;
	flagType = 0;
	numTribes = 0;
	hasRocketBuilders = false;
	level = false;
	terrain.minHeight = terrain.maxHeight = 0.0f;
	terrain.minPos = terrain.maxPos = Vector3(0.0f, 0.0f, 0.0f);
	terrain.water = terrain.land = 0;
	for (int i = 0; i < 4; i++) {
		Object* flag = new Object('fla1');
		flagObjects[i] = flag;
		map->copyObjectParms(flag, 'fla1');
		flag->yOffset = -400.0f;
		flag->flags &= ~(OBJ_SHADOW | OBJ_LANDING_FX);
		flag->friction = 1.0f;
		flag->flags2 = 0;
		flag->viewDist = 10000.0f;
	}
	flags &= ~(OBJ_RIPPLES | OBJ_LANDING_FX);
}

void Town::give(int feeling)
{
	if (feeling == 1) {
		if (love < 45) {
			love++;
		}
	} else if (feeling == 2) {
		if (love > -45) {
			love--;
		}
	}
	int change = love / 15;
	if (change > 3) {
		change = 3;
	}
	if (change < -3) {
		change = -3;
	}
	loveChange = change;
}

WorkPlace* Town::findConstruction()
{
	Object* objects[64];
	int count = objMgr->findClosest(pos, 5000.0f, buildTypes, objects, 64);
	for (int i = 0; i < count; i++) {
		WorkPlace* w = (WorkPlace*)objects[i];
		if (w->townId == id && !w->isBuilt() && w->progress >= 0 && w->refs < w->maxWorkers) {
			if (!w->isType(stage4Types) || buildMonument()) {
				return w;
			}
		}
	}
	return 0;
}

WorkPlace* Town::createWorkplace(int t, float x, float z)
{
	WorkPlace* w = (WorkPlace*)map->createObject(t, x, z);
	if (!w->isType('wal*')) {
		float d = distFrom(w);
		if (d > buildRadius) {
			buildRadius = d;
		}
	}
	w->townId = id;
	statsCurrent = false;
	return w;
}

int Town::numObjects(char* types, float range)
{
	return objMgr->numClosest(pos, range, types);
}

void Town::allGive(Vector3& p, int feeling)
{
	Object* objects[32];
	int count = objMgr->findClosest(p, 2000.0f, "man*|wom*", objects, 32);
	for (int i = 0; i < count; i++) {
		((Human*)objects[i])->give(feeling);
	}
}

bool Town::isHate()
{
	return buildType == 2;
}

int Town::maxWalls()
{
	if (isHate()) {
		return 16;
	}
	return 12;
}

bool Town::allBuilt()
{
	if (stages[0] >= stage1Goal && stages[1] >= 1 && stages[2] >= 1 && stages[3] >= 1 && walls >= maxWalls()) {
		return true;
	}
	return false;
}

bool Town::buildMonument()
{
	if (hasRocketBuilders) {
		return true;
	}
	if (stages[0] >= stage1Goal && stages[1] >= 1 && stages[2] >= 1 && stages[3] == 0) {
		return true;
	}
	return false;
}

void Town::load(Stream* s)
{
	int tag;
	while ((tag = s->readInt()) != 0) {
		switch (tag) {
		case 'LOVE':
			love = s->readInt();
			buildType = s->readInt();
			break;
		}
	}
}

void Town::save(Stream* s)
{
	s->writeInt('LOVE');
	s->writeInt(love);
	s->writeInt(buildType);
	s->writeInt(0);
}

void Town::forceDisaster(int kind)
{
	switch (kind) {
	case 5:
		{
			Fire* fire = new Fire(dosh->pos, this);
			niceMap->setMark(fire, 1);
		}
		break;
	case 4: {
		Volcano* volcano = new Volcano(dosh->pos);
		volcano->pos.z += 1.0f;
		volcano->pos.x += 1.0f;
		niceMap->setMark(volcano, 1);
		break;
	}
	case 1:
		{
			Object* tornado = new Tornado(this, terrain.minPos);
			niceMap->setMark(tornado, 1);
		}
		break;
	case 6:
		{
			Object* rain = new Rain(this, terrain.minPos);
			niceMap->setMark(rain, 1);
		}
		break;
	case 3: {
		Town* home = (Town*)objMgr->findClosest(pos, 20000.0f, 'Town', this);
		if (home) {
			niceMap->setMark(this, 1);
			Vector3 p = pos;
			p.y += 8000.0f;
			Norty* norty = new Norty('nou2', home, this, p);
		}
		break;
	}
	case 2: {
		Object* home = objMgr->findClosest(pos, 20000.0f, "Town", this);
		if (home) {
			niceMap->setMark(this, 1);
			for (int j = 0; j < 10; j++) {
				Vector3 p = pos;
				p.x += (rand() & 2047) - 1024;
				p.z += (rand() & 2047) - 1024;
				p.y += (rand() & 511) + 3000;
				Norty* norty = new Norty('nou1', (Town*)home, this, p);
			}
		}
		break;
	}
	}
}

static inline float randomAngle()
{
	return (float)(rand() & 4095) * 0.0015339807878856412;
}

void Town::checkFire()
{
	if (stages[0] >= stage1Goal && distFrom(dosh) < 5000.0f && terrain.water < 20 && trees < 5 && !objMgr->find(disTypes, 0)) {
		sys->getLog(0)->printf("Disaster: Fire\n");
		float angle = 0.0015339807878856412 * (float)(rand() & 4095);
		float sine = sinf(angle);
		float cosine = cosf(angle);
		float x = 4000.0f * -sine;
		float z = 4000.0f * cosine;
		Vector3 p = pos;
		Vector2 offset(x, z);
		p.x += offset.x;
		p.z += offset.y;
		Fire* fire = new Fire(p, this);
		stats->add(STAT_NUMDISASTERS, 1);
		niceMap->setMark(fire, 1);
	}
}

void Town::checkNorty()
{
	if (!humans) {
		return;
	}
	if (love >= 0) {
		return;
	}
	if (distFrom(dosh) > 5000.0f) {
		return;
	}
	Object* towns[32];
	int count = objMgr->findClosest(pos, 20000.0f, "Town", towns, 32);
	for (int i = 0; i < count; i++) {
		Town* t = (Town*)towns[i];
		if (t != this && t->humans && t->love - love > 20 && t->love > 0 && t->stages[0] && t->stages[0] >= t->stage1Goal
		    && stages[0] < stage1Goal && t->distFrom(dosh) < 5000.0f && !objMgr->find(disTypes, 0)) {
			if (dosh->heightIndex < 7) {
				sys->getLog(0)->printf("Disaster: Norty\n");
				for (int j = 0; j < 10; j++) {
					Vector3 p = pos;
					p.x += (rand() & 2047) - 1024;
					p.z += (rand() & 2047) - 1024;
					p.y += (rand() & 511) + 3000;
					Norty* norty = new Norty('nou1', t, this, p);
				}
			} else {
				sys->getLog(0)->printf("Disaster: Big Norty\n");
				new Norty('nou2', t, this, pos);
			}
			stats->add(STAT_NUMDISASTERS, 1);
			niceMap->setMark(this, 1);
			break;
		}
	}
}

Colour Town::getFlagColour(int i)
{
	switch (flagObjects[i]->shapeId) {
	case 'fla1':
		return Colour::RED;
	case 'fla2':
		return Colour::GREEN;
	case 'fla3':
		return Colour::BLUE;
	case 'fla4':
		return Colour::YELLOW;
	default:
		return Colour::WHITE;
	}
}

void Town::getFlagTypes(int* out, int red, int green, int blue, int yellow)
{
	int mask = 0;
	if (red) {
		mask |= 1;
	}
	if (green) {
		mask |= 2;
	}
	if (blue) {
		mask |= 4;
	}
	if (yellow) {
		mask |= 8;
	}
	for (int i = 0; i < 4; i++) {
		out[i] = flagCols[mask][i];
	}
}

void Town::updateFlags()
{
	int mask = 0;
	numTribes = 0;
	if (population[0]) {
		mask |= 1;
		numTribes++;
	}
	if (population[1]) {
		mask |= 2;
		numTribes++;
	}
	if (population[2]) {
		mask |= 4;
		numTribes++;
	}
	if (population[3]) {
		mask |= 8;
		numTribes++;
	}
	flagType = mask;
	if (humans) {
		int types[4];
		getFlagTypes(types, population[0], population[1], population[2], population[3]);
		for (int i = 0; i < 4; i++) {
			Object* flag = flagObjects[i];
			flag->setShape(flagShps[types[i]], false);
			flag->rotY = flagRot[i];
			Vector3 p = pos;
			p.x += flagPos[i][0];
			p.z += flagPos[i][1];
			p.y = map->getHeight(p.x, p.z, 0);
			flag->moveTo(p);
			if (!flag->shape) {
				sys->getLog(1)->printf("BAD flags shape");
			}
			int colour = 0;
			switch (flag->shapeId) {
			case 'fla1':
				colour = 1;
				break;
			case 'fla2':
				colour = 2;
				break;
			case 'fla3':
				colour = 3;
				break;
			case 'fla4':
				colour = 4;
				break;
			}
			int v = map->getVertex(flag->pos.x, flag->pos.z);
			if (v > 0) {
				map->colourVertex(v, 2, colour, 1);
			}
		}
	}
}

static inline int countBuildings(Town* town, char* types, bool built = true)
{
	Object* objects[32];
	int count = objMgr->findClosest(town->pos, 5000.0f, types, objects, 32);
	int num = 0;
	for (int i = 0; i < count; i++) {
		WorkPlace* w = (WorkPlace*)objects[i];
		if (w->townId == town->id && (!built || w->isBuilt())) {
			num++;
		}
	}
	return num;
}

static inline int removeBuildings(Town* town, char* types)
{
	Object* objects[32];
	int count = objMgr->findClosest(town->pos, 5000.0f, types, objects, 32);
	int num = 0;
	for (int i = 0; i < count; i++) {
		WorkPlace* w = (WorkPlace*)objects[i];
		if (w->townId == town->id) {
			w->destroy(false, false, false);
			num++;
		}
	}
	return num;
}

static inline WorkPlace* randomField(Vector3& p)
{
	Object* objects[32];
	int count = objMgr->findClosest(p, 5000.0f, "fil*", objects, 32);
	if (!count) {
		return 0;
	}
	return (WorkPlace*)objects[rand() % count];
}

static inline void startTornado(Town* town)
{
	Tornado* tornado = new Tornado(town, town->terrain.minPos);
	stats->add(STAT_NUMDISASTERS, 1);
	niceMap->setMark(tornado, 1);
}

static inline void startRain(Town* town)
{
	Rain* rain = new Rain(town, town->terrain.minPos);
	stats->add(STAT_NUMDISASTERS, 1);
	niceMap->setMark(rain, 1);
}

void Town::update()
{
	bool refresh = false;
	if (stages[3]) {
		niceMap->addIcon(3, pos, 0.0f);
	} else if (monumentSites) {
		niceMap->addIcon(4, pos, 0.0f);
	} else {
		niceMap->addIcon(5, pos, 0.0f);
	}
	if (sun->timeInSeconds() >= 1800.0f) {
		light.type = 2;
		light.pos = pos;
		light.pos.y += 500.0f;
		light.nearDist = 200.0f;
		light.farDist = 4000.0f;
		lightMgr->addLight(&light);
	}
	if (flagType && !(updateTime & 3) && doshCam->modeFrames > 10 && !sun->night) {
		int music = townMusic[flagType];
		if (defaultMonuments) {
			music = 12;
		} else if (hateMonuments) {
			music = 11;
		} else if (loveMonuments) {
			music = (id & 1) ? 9 : 10;
		}
		sndMgr->playGroup(music, this);
	}
	if (!statsCurrent || forceRefresh) {
		if (forceRefresh) {
			updateTime = 0;
			forceRefresh = false;
		} else if (updateTime > 600) {
			updateTime = 600 - (rand() & 63);
		}
	}
	if (updateTime) {
		updateTime--;
	} else {
		refresh = true;
	}
	if (refresh) {
		updateTime = (rand() & 63) + 1200;
		level = map->isLevel(pos, 600.0f, Human::buildAreaLevelRng);
		map->statSearch(pos, 3000.0f, &terrain);
		stages[0] = countBuildings(this, stage1Types);
		stages[1] = countBuildings(this, stage2Types);
		stages[2] = countBuildings(this, stage3Types);
		hateMonuments = countBuildings(this, "Mem*");
		loveMonuments = countBuildings(this, "mem*");
		defaultMonuments = countBuildings(this, "mem0|Mem0");
		stages[3] = hateMonuments + loveMonuments + defaultMonuments;
		monumentSites = countBuildings(this, stage4Types, false);
		fields = countBuildings(this, fieldTypes);
		walls = countBuildings(this, wallTypes);
		flowers = objMgr->numClosest(pos, 2000.0f, flowerTypes);
		char* animals = cattleTypes;
		cattle = objMgr->numClosest(pos, 5000.0f, animals);
		birds = objMgr->numClosest(pos, 5000.0f, "bird");
		trees = objMgr->numClosest(pos, 3000.0f, "tre*");
		if (!buildMonument() || !humans) {
			population[0] = objMgr->numClosest(pos, 5000.0f, "manr");
			population[0] += objMgr->numClosest(pos, 5000.0f, "womr");
			population[2] = objMgr->numClosest(pos, 5000.0f, "manb");
			population[2] += objMgr->numClosest(pos, 5000.0f, "womb");
			population[3] = objMgr->numClosest(pos, 5000.0f, "many");
			population[3] += objMgr->numClosest(pos, 5000.0f, "womy");
			population[1] = objMgr->numClosest(pos, 5000.0f, "mang");
			population[1] += objMgr->numClosest(pos, 5000.0f, "womg");
			humans = population[0] + population[1] + population[2] + population[3];
		}
		stage1Goal = 2;
		if (population[0]) {
			stage1Goal += 2;
		}
		if (population[1]) {
			stage1Goal += 2;
		}
		if (population[2]) {
			stage1Goal += 2;
		}
		if (population[3]) {
			stage1Goal += 2;
		}
		if (cattle < stage1Goal + 2) {
			WorkPlace* field = randomField(pos);
			if (field && field->isBuilt()) {
				Vector3 p = field->pos;
				p.x += 100.0 * ((rand() & 255) / 256.0f - 0.5);
				p.z += 100.0 * ((rand() & 255) / 256.0f - 0.5);
				int kinds[5];
				int count = 0;
				if (population[0]) {
					kinds[count++] = 'anm5';
				}
				if (population[3]) {
					kinds[count++] = 'anm3';
				}
				if (population[1]) {
					kinds[count++] = 'anm1';
				}
				if (population[2]) {
					kinds[count++] = 'anm4';
				}
				if (count == 4) {
					kinds[count++] = 'anm2';
				}
				if (count) {
					FlockObj* cow = flockMgr->add(kinds[rand() % count], p);
					if (cow) {
						cow->rotY = field->rotY;
						cow->scale = 0.0f;
					}
				}
			}
		}
		int removed = 0;
		if (isHate()) {
			removed += removeBuildings(this, "tem*");
			removed += removeBuildings(this, "wal4");
			removed += removeBuildings(this, "mem*");
		}
		if (buildType == 1) {
			removed += removeBuildings(this, "gun*");
			removed += removeBuildings(this, "tow*");
			removed += removeBuildings(this, "wal1|wal2");
			removed += removeBuildings(this, "Mem*");
		}
		if (!removed) {
			int change = love / 15;
			if (change > 3) {
				change = 3;
			}
			if (change < -3) {
				change = -3;
			}
			loveChange = change;
			if (loveChange <= -3) {
				buildType = 2;
			}
			if (loveChange >= 3) {
				buildType = 1;
			}
		}
		updateFlags();
		float minutes = sun->timeInSeconds() / 60.0f;
		if (minutes < 27.0f && minutes > 2.0f && stats->get(STAT_DAY) >= 4 && !stats->get(STAT_NUMDISASTERS)) {
			checkNorty();
			if (pos.y < 500.0f && stages[0] >= stage1Goal && distFrom(dosh) < 5000.0f && terrain.maxHeight >= 1000.0f
			    && terrain.water >= 100 && !objMgr->find(disTypes, 0)) {
				sys->getLog(0)->printf("Disaster: Tornado\n");
				startTornado(this);
			}
			if (pos.y < 500.0f && stages[0] >= stage1Goal && distFrom(dosh) < 5000.0f && terrain.maxHeight < 500.0f
			    && terrain.water >= 100 && !objMgr->find(disTypes, 0)) {
				sys->getLog(0)->printf("Disaster: Rain\n");
				startRain(this);
			}
			checkFire();
		}
		if (!humans && !stages[0] && !stages[1] && !stages[2] && !stages[3] && !refs) {
			for (int i = 0; i < 4; i++) {
				Object* flag = flagObjects[i];
				int vertex = map->getVertex(flag->pos.x, flag->pos.z);
				if (vertex > 0) {
					map->colourVertex(vertex, 2, 0, 1);
				}
				flagObjects[i]->kill();
			}
			kill();
		}
		statsCurrent = true;
	}
	float height = 0.0f;
	if (stages[0] < stage1Goal || !humans) {
		height = -400.0f;
	}
	for (int i = 0; i < 4; i++) {
		Object* flag = flagObjects[i];
		if (flag->yOffset < height) {
			flag->yOffset += 0.5;
		} else if (flag->yOffset > height) {
			flag->yOffset -= 0.5;
		}
		if (flag->yOffset > -300.0f) {
			flag->flags2 = 1;
			flag->flags |= OBJ_SHADOW;
		} else {
			flag->flags2 = 0;
			flag->flags &= ~OBJ_SHADOW;
		}
	}
	Object::update();
}

int memCompNAs[] = {
	97, 98, 98, 98, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110,
};

unsigned int boxes[] = {
	'box1', 'box2', 'box3', 'box4', 'box5',
};

static unsigned int boxList[] = {
	'box5', 'box2', 'box3', 'box4',
};

static unsigned int specialAnimal[] = {
	'anm8', 'anm6', 'anm7', 'anm9',
};

Rocket::Rocket() : Monument('memR')
{
	timer = 0;
	flags2 = 1;
	collisionMask &= ~1;
	viewDist = 10000.0f;
	rotY = 0.0f;
	radius = 2000.0f;
	refs++;
}

void Rocket::update()
{
	if (isType("memR|MemR")) {
		if (isBuilt() && !timer) {
			timer = 1;
		}
		if (timer) {
			Vector3 exhaust = pos;
			Vector3 smokePoint = exhaust;
			exhaust.z += 100.0f;
			exhaust.y += 200.0f;
			smokePoint.z += 100.0f;
			smokePoint.y += 100.0f;
			partMgr->add(exhaust);
			timer++;
			sndMgr->playFX(190, false, this);
			if (timer < 3000) {
				rotX = (0.000001f * timer) * (0.0015339807878856412 * (float)(rand() & 4095) - 3.141592653589793);
				if (!(rand() & 15)) {
					effMgr->add(9, smokePoint, 2.0f, 0);
				}
			} else {
				if (!(rand() & 3)) {
					effMgr->add(11, exhaust, 0.5f, 0);
				}
				for (int i = 0; i < 3; i++) {
					partMgr->add(exhaust);
				}
				rotX = 0.0f;
				vel.y += 0.005 + -gravity;
			}
		}
		if (timer > 3000) {
			doshCam->setMode(CAM_ROCKET, this);
		}
		if (timer > 4200) {
			currGameMode->procEvent(GAME_CREDITS);
		}
		if (!objMgr->find('laun', 0) && buildNum > 2) {
			Object* launch = new Object('laun');
			map->copyObjectParms(launch, 'memR');
			launch->viewDist = 10000.0f;
			launch->pos = pos;
			launch->flags2 = 1;
			launch->type = 'laun';
			launch->radius = 2000.0f;
			map->updateObject(launch);
		}
	}
	WorkPlace::update();
}

Monument::Monument(int t) : WorkPlace(t)
{
	monumentType = 0;
}

void Monument::procEvent(int event)
{
	switch (event) {
	case EVT_CAMERA_ARRIVED:
		if (monumentType <= 16 && isBuilt()) {
			int e = memCompNAs[monumentType];
			if (e < 150) {
				Sodoru::trigger(e);
			}
		}
		break;
	default:
		WorkPlace::procEvent(event);
	}
}

void Monument::load(Stream* s)
{
	monumentType = s->readInt();
	WorkPlace::load(s);
}

void Monument::save(Stream* s)
{
	s->writeInt(monumentType);
	WorkPlace::save(s);
}

static inline BuildDef* findBuildDef(unsigned int t)
{
	for (BuildDef* d = buildDefs; d->shapes[4]; d++) {
		if (d->shapes[4] == t) {
			return d;
		}
	}
	return 0;
}

static inline void loadBuildShapes(WorkPlace* w, unsigned int t)
{
	BuildDef* d = findBuildDef(t);
	w->def = d;
	if (d) {
		w->buildTime = (int)Human::buildTimes[d->stage];
		for (int i = 0; i < 6; i++) {
			if (d->shapes[i]) {
				w->buildShapes[i] = shpMgr.getShape(d->shapes[i]);
			} else {
				w->buildShapes[i] = 0;
			}
		}
	}
}

void Monument::buildChange()
{
	Town* town = (Town*)objMgr->findClosest(pos, 5000.0f, 'Town', 0);
	if (buildNum) {
		flags2 = 1;
	}
	bool hate = false;
	int index = 0;
	if (town) {
		if (town->flowers) {
			index = monumentOrder[town->flagType];
		}
		hate = town->isHate();
	}
	switch (buildNum) {
	case 9:
		niceMap->setMark(this, 3);
		if (monumentType) {
			int bitIndex = monumentType - 1;
			int bit = 1 << bitIndex;
			if (hate) {
				stats->bitOR(STAT_HATEMON, bit);
				gameOptions.hateMask |= bit;
			} else {
				stats->bitOR(STAT_LOVEMON, bit);
				gameOptions.loveMask |= bit;
			}
		}
		if (town) {
			town->forceRefresh = true;
		}
		if (monumentType == 16) {
			doshCam->setMode(CAM_MONUMENT, this);
		}
		break;
	case 1:
		Sodoru::trigger(5);
		niceMap->setMark(this, 2);
	case 2:
	case 3:
	case 4:
		Sodoru::trigger(6);
		if (town && !monumentType) {
			unsigned int* types;
			if (hate) {
				types = monumentsHate;
			} else {
				types = monumentsLove;
			}
			int builtMask = allStatsOR(STAT_LOVEMON) | allStatsOR(STAT_HATEMON);
			if (index && builtMask == 0x7fff) {
				index = 16;
			}
			if (town->hasRocketBuilders && town->flowers) {
				index = 17;
			}
			loadBuildShapes(this, types[index]);
			type = types[index];
			monumentType = index;
		}
		break;
	}
}

WorkPlace::WorkPlace(int t) : Object(t), stateAnim(this)
{
	buildNum = 0;
	buildTime = 0;
	progress = 0;
	unused1D8 = 1;
	rotY = randomAngle();
	unused218 = 0;
	giftBoxFlags = 0;
	sinkTimer = 0;
	need = 0;
	constructionFrames = 0;
	level = true;
	askedForHelp = false;
	hasSleeper = false;
	obstructed = false;
	anim = &stateAnim;
	loadBuildShapes(this, t);
	setShape(0, false);
	hasSmoke = false;
	smoke = -1;
	for (SmokeDef* d = objSmoke; d->type; d++) {
		if (d->type == type) {
			hasSmoke = true;
			smokePos.set(d->x, d->y, d->z);
			break;
		}
	}
	townId = 0;
	if (isType(stage4Types)) {
		maxWorkers = 100;
	} else if (isType(stage3Types)) {
		maxWorkers = 10;
	} else if (isType(stage2Types)) {
		maxWorkers = 5;
	} else {
		maxWorkers = 2;
	}
}

void WorkPlace::procEvent(int event)
{
	switch (event) {
	case EVT_DAY_END:
		break;
	case EVT_EARTHQUAKE:
		if (isPer(31)) {
			destroy(false, false, true);
		}
		break;
	case EVT_FIRE:
		destroy(false, false, true);
		break;
	}
}

bool WorkPlace::destroy(bool blameDosh, bool debris, bool fire)
{
	if (!held && onGround) {
		flags &= ~OBJ_SAVED;
		flags2 = 0;
		viewDist = 10000.0f;
		if (progress < 0) {
			return true;
		}
		Town* town = (Town*)objMgr->findClosest(pos, 5000.0f, 'Town', this);
		if (town) {
			town->statsCurrent = false;
			if (blameDosh) {
				town->allGive(pos, 2);
			}
		}
		if (blameDosh) {
			stats->add(STAT_BREAKBUILDING, 1);
		}
		if (buildNum >= 2 && (debris | fire)) {
			int effect = 0;
			unsigned int properties = def->shapes[5];
			if (properties & 4) {
				effect = 16;
			} else if (properties & 8) {
				effect = 17;
			}
			if (effect) {
				if (properties & 2) {
					sndMgr->playFX(195, false, this);
					for (int i = 0; i < 3; i++) {
						Vector3 p = pos;
						float range = radius / 2.0f;
						p.x += 2.0f * range * ((rand() & 255) / 256.0f - 0.5);
						p.z += 2.0f * range * ((rand() & 255) / 256.0f - 0.5);
						if (debris) {
							effMgr->add(effect, p, 1.0f, 0);
						}
						if (fire) {
							smokeMgr->add(p, 20, 3);
						}
					}
				} else if (properties & 1) {
					sndMgr->playFX(194, false, this);
					if (fire) {
						smokeMgr->add(pos, 20, 3);
					}
					if (debris) {
						effMgr->add(effect, pos, 1.0f, 0);
					}
				}
			} else {
				sndMgr->playFX(193, false, this);
				if (fire) {
					smokeMgr->add(pos, 20, 3);
				}
			}
		}
		sinkTimer = 180;
		progress = -1;
		if (smoke >= 0) {
			smokeMgr->stop(smoke);
		}
		if (isType(breakTypes)) {
			smokeMgr->add(pos, 60, 1);
		}
		return true;
	}
	return false;
}

bool WorkPlace::isBuilt()
{
	return progress >= buildTime;
}

bool WorkPlace::pickup()
{
	if (isType(hasboxTypes) && !(giftBoxFlags & 1)) {
		if (isType("mem*|Mem*")) {
			map->createObject('box6', pos.x, pos.z);
		} else if (rand() % 10 <= 7) {
			unsigned int box = boxes[rand() % 5];
			if (box == 'box1' && objMgr->numClosest(pos, 5000.0f, "man*|wom*") > 12) {
				box = 'box3';
			}
			if (box == 'box2' && objMgr->numClosest(pos, 5000.0f, "tr**") > 12) {
				box = 'box4';
			}
			map->createObject(box, pos.x, pos.z);
			Sodoru::trigger(44);
			sndMgr->playFX(118, false, 0);
		}
		giftBoxFlags |= 1;
	}
	return true;
}

void WorkPlace::moveTo(Vector3& p)
{
	pos = p;
}

float WorkPlace::applyForce(Vector3 force, Object* obj)
{
	float strength = Object::applyForce(force, obj);
	if (strength > 5.0f) {
		destroy(obj->isType("dos1|shck"), true, obj->flags & OBJ_SHOCKWAVE);
	}
	return strength;
}

void WorkPlace::hitGround()
{
	if (rotX > 0.19634954084936207) {
		destroy(false, true, false);
	}
	Object::hitGround();
}

void WorkPlace::drawShape(Gfx& g, Material* mat)
{
	g.loadMatrix(&mtx, true);
	if (mat) {
		g.useShapeMaterial(mat);
	}
	if (shape) {
		if (anim) {
			doShapeTick();
		}
		g.drawShape(shape);
	} else if (buildNum) {
		int count = cycleShapes[buildNum][0];
		for (int i = 0; i < count; i++) {
			int index = cycleShapes[buildNum][i + 1];
			if (buildShapes[index]) {
				g.drawShape(buildShapes[index]);
			}
		}
	}
	g.useShapeMaterial(0);
}

void WorkPlace::buildChange()
{
	if (buildNum >= 2) {
		flags2 = 1;
	} else {
		flags2 = 0;
	}
}

void WorkPlace::calcBuildNum(bool notify)
{
	if (progress > 0) {
		int n = progress / (buildTime / 10);
		if (n > 9) {
			n = 9;
		}
		if (n != buildNum) {
			checkObstruction();
			if (!obstructed) {
				buildNum = n;
				if (buildNum == 9) {
					progress = buildTime;
				}
				if (notify) {
					buildChange();
				}
			}
		}
	}
}

void WorkPlace::checkObstruction()
{
	Object* objects[16];
	int old = flags2;
	flags2 = 1;
	int count = objMgr->collDetect(this, objects, 16);
	obstructed = false;
	updateCollObj();
	for (int i = 0; i < count; i++) {
		if (!objects[i]->isType("man*|wom*") && !objects[i]->isType("flo*")) {
			objects[i]->updateCollObj();
			if (coll[0].isTouching(objects[i]->coll)) {
				obstructed = true;
				break;
			}
		}
	}
	flags2 = old;
}

static inline void releaseBuildShapes(WorkPlace* w)
{
	for (int i = 0; i < 6; i++) {
		if (w->buildShapes[i]) {
			shpMgr.releaseShape(w->buildShapes[i]);
			w->buildShapes[i] = 0;
		}
	}
}

void WorkPlace::update()
{
#ifdef VERSION_PAL
	if (progress >= 0 && isEvery(1)) {
#else
	if (progress > 0 && isEvery(1)) {
#endif
		if (!held) {
			checkObstruction();
			if (!map->isGrass(pos.x, pos.z) && progress > 10) {
				progress -= 10;
				if (progress <= 0) {
					progress = -1;
				}
			}
		}
#ifdef VERSION_PAL
		calcBuildNum(true);
#endif
	}
	if (blockActive) {
		stateAnim.update();
		if (onGround && hasSleeper) {
			hasSleeper = false;
			Vector3 p = pos;
			p.y += radius;
			effMgr->update(7, p, this, 1.0f);
			sndMgr->playFX(150, false, this);
		}
		if (progress >= 0) {
#ifdef VERSION_JP
			calcBuildNum(true);
#endif
			if (buildNum) {
				friction = 0.2f;
			} else {
				friction = 1.0f;
			}
			need = 0;
			if (obstructed) {
				need = 7;
			}
			if (!isBuilt()) {
				if (!map->isGrass(pos.x, pos.z)) {
					need = 1;
				}
				if (pos.y < 10.0f) {
					need = 2;
				}
				level = map->isLevel(pos, collRadius, Human::buildAreaLevelRng);
				constructionFrames++;
			}
		} else {
			flags &= ~(OBJ_SAVED | OBJ_RIPPLES | OBJ_LANDING_FX);
			if (progress < -1000) {
				releaseBuildShapes(this);
				Object::kill();
			} else {
				progress--;
			}
		}
		if (hasSmoke && isBuilt()) {
			if (smoke >= 0) {
				if (smokeMgr->isActive(smoke)) {
					Vector3 p(smokePos.x, smokePos.z, smokePos.y);
					p.scale(1.0 / scale);
					PSMTXMultVec(mtx.m, &p, &p);
					smokeMgr->set(smoke, p);
				} else {
					smoke = -1;
				}
			} else if (!(rand() & 4095)) {
				smoke = smokeMgr->add(pos, 60, 2);
			}
		}
		if (pos.y < 0.0f && !held) {
			sinkTimer++;
		} else if (sinkTimer < 180) {
			sinkTimer = 0;
		}
		if (sinkTimer) {
			if (sinkTimer >= 180) {
				if (progress >= 0) {
					progress = -1;
				}
				yOffset -= 0.5f;
				rotX += 0.002f;
			} else {
				yOffset = 4.0f * ((rand() & 255) / 256.0f);
				rotX = 0.025 * ((rand() & 255) / 256.0f - 0.5);
			}
		}
		Object::update();
	}
}

void WorkPlace::load(Stream* s)
{
	int tag;
	while ((tag = s->readInt()) != 0) {
		switch (tag) {
		case 'SET1':
			progress = s->readInt();
			giftBoxFlags = s->readInt();
			calcBuildNum(false);
			WorkPlace::buildChange();
			break;
		case 'TOWN':
			townId = s->readInt();
			break;
		}
	}
}

void WorkPlace::save(Stream* s)
{
	s->writeInt('SET1');
	s->writeInt(progress);
	s->writeInt(giftBoxFlags);
	s->writeInt('TOWN');
	s->writeInt(townId);
	s->writeInt(0);
}

GiftBox::GiftBox(unsigned int t) : Object(t)
{
}

void GiftBox::update()
{
	if (blockActive) {
		Object::update();
		if (onGround) {
			flags2 = 1;
		}
	}
}

float GiftBox::applyForce(Vector3 force, Object* obj)
{
	float strength = Object::applyForce(force, obj);
	if (force.length() < 1.0f) {
		return strength;
	}
	stats->add(STAT_OPENBOX, 1);
	sndMgr->playFX(119, false, 0);
	if (type == 'box1') {
		type = boxList[rand() & 3];
	}
	switch (type) {
	case 'box3':
		for (int i = 0; i < 9; i++) {
			feelMgr->add(pos, 1);
		}
		break;
	case 'box4':
		for (int i = 0; i < 9; i++) {
			feelMgr->add(pos, 2);
		}
		break;
	case 'box5': {
		int count = (rand() & 3) + 1;
		for (int i = 0; i < count; i++) {
			int human = (rand() & 1) ? 'wom*' : 'man*';
			human = (human & ~255) | (signed char)"rgby"[rand() & 3];
			Vector3 p = pos;
			p.x += (rand() & 127) - 64;
			p.z += (rand() & 127) - 64;
			map->createObject(human, p.x, p.z);
		}
		break;
	}
	case 'box2':
		for (int i = 0; i < 8; i++) {
			Vector3 p = pos;
			p.x += (rand() & 1023) - 512;
			p.z += (rand() & 1023) - 512;
			newTree(p.x, p.z);
		}
		break;
	case 'boxS': {
		int animal;
		if (pos.y <= water->level) {
			animal = 'dolp';
		} else {
			animal = specialAnimal[rand() & 3];
		}
		flockMgr->add(animal, pos);
		break;
	}
	}
	effMgr->add(6, pos, 1.0f, 0);
	kill();
	return 0.0f;
}

GrudgeFlower::GrudgeFlower(int t) : Object(t)
{
	gravity *= 0.25;
	flags |= OBJ_BILLBOARD | OBJ_BILLBOARD_Y;
	flags2 = 1;
#ifdef VERSION_PAL
	collisionMask &= ~2;
#endif
	timer = 0;
}

void GrudgeFlower::procEvent(int event)
{
	switch (event) {
	case EVT_DAY_END:
		flags &= ~OBJ_SAVED;
		newTree(pos.x, pos.z);
		break;
	}
}

void GrudgeFlower::update()
{
	if (pos.y <= water->level || onGround) {
		if (!onGround) {
			vel.scale(0.9f);
			vel.y -= 1.1 * gravity;
		} else {
			vel.set(0.0f, 0.0f, 0.0f);
		}
		timer = 0;
	} else {
		if (vel.y < -5.0f) {
			timer = 1;
		}
		if (timer == 1) {
			if (vel.y < 2.0f) {
				vel.y += 0.1 * fabsf(vel.y) + 0.5;
			} else {
				rotY = 0.1 * (0.0015339807878856412 * (float)(rand() & 4095));
				timer = 0;
			}
			vel.x *= 0.95;
			vel.z *= 0.95;
		}
		float angle = rotY;
		vel.x += 0.1 * -sinf(angle);
		vel.z += 0.1 * cosf(angle);
	}
	simpleUpdate();
}

Flower::Flower(int t) : Object(t)
{
	flags |= OBJ_SHADOW;
	flags2 = 1;
	spiral = 0;
	timer = 180;
	state = 6;
	scale = 0.0f;
	offGrassTime = 0;
}

static inline void resetRamp(ColourRamp& ramp)
{
	ramp.num = 0;
}

void Flower::startPower(Town* town)
{
	startPos = town->pos;
	spiral = new StarSpiral(800.0f, 800.0f);
	spiral->moveTo(pos);
	resetRamp(spiral->ramp);
	spiral->ramp.add(town->getFlagColour(0));
	spiral->ramp.add(town->getFlagColour(1));
	spiral->ramp.add(town->getFlagColour(2));
	spiral->ramp.add(town->getFlagColour(3));
	flags2 = 0;
	gravity = 0.0f;
	viewDist = 10000.0f;
	state = 2;
}

bool Flower::pickup()
{
	return state == 1;
}

void Flower::load(Stream* s)
{
	state = s->readInt();
	if (state == 2) {
		state = 4;
	} else {
		state = 0;
	}
}

void Flower::save(Stream* s)
{
	s->writeInt(state);
}

static inline void checkFlowerPower(Flower* flower)
{
	if (!objMgr->findClosest(flower->pos, 2000.0f, "flo2", flower) && flower->onGround) {
		WorkPlace* monument = (WorkPlace*)objMgr->findClosest(flower->pos, 2000.0f, "mem*|Mem*", 0);
		Town* town = (Town*)objMgr->findClosest(flower->pos, 2000.0f, "Town", 0);
		if (monument && town && monument->progress > 0 && monument->buildNum < 4) {
			flower->startPower(town);
		}
	}
}

static inline void moveFlower(Vector3& pos, Vector3 target, float height)
{
	Vector3 delta = target;
	delta -= pos;
	delta.y += height;
	limitLength(delta, 2.0f);
	pos += delta;
}

void Flower::update()
{
	if (state != 2 && state != 3) {
		niceMap->addIcon(2, pos, 0.0f);
	}
	if (blockActive) {
		switch (state) {
		case 6:
			pos.y += 1000.0f;
			scale = 1.0f;
			state = 5;
			break;
		case 5:
			if (scale < 5.0f) {
				scale += 0.01;
			} else {
				state = 0;
				flags2 = 1;
			}
			break;
		case 4:
			if (timer) {
				timer--;
				Town* town = (Town*)objMgr->findClosest(pos, 2000.0f, "Town", 0);
				if (town) {
					startPower(town);
					pos = startPos;
					pos.y += 800.0f;
				}
			} else {
				state = 1;
			}
			break;
		case 0:
			if (timer) {
				timer--;
			} else if (onGround) {
				state = 1;
				Object* flowers[16];
				int count = objMgr->find('flo2', flowers, 16);
				for (int i = 0; i < count; i++) {
					Flower* other = (Flower*)flowers[i];
					if (other != this && other->state == 1) {
						state = 3;
						break;
					}
				}
				checkFlowerPower(this);
			}
			break;
		case 1:
			if (onGround) {
				if (!map->isGrass(pos.x, pos.z)) {
					if (offGrassTime++ > 180) {
						state = 3;
					}
				} else {
					offGrassTime = 0;
				}
				checkFlowerPower(this);
			}
			break;
		case 2:
			if (!spiral) {
				state = 4;
				break;
			}
			vel.set(0.0f, 0.0f, 0.0f);
			rotY -= 0.02;
			moveFlower(pos, startPos, 800.0f);
			if (isEvery(1)) {
#ifdef VERSION_PAL
				const float searchRadius = 2000.0f;
#else
				const float searchRadius = 1000.0f;
#endif
				WorkPlace* monument = (WorkPlace*)objMgr->findClosest(pos, searchRadius, "mem*|Mem*", 0);
				if (monument) {
					if (monument->isBuilt() || monument->progress < 0) {
						state = 3;
					}
				} else {
					state = 3;
				}
			}
			break;
		case 3:
			flags2 = 0;
			vel.set(0.0f, 0.0f, 0.0f);
			flags &= ~OBJ_SAVED;
			startPos = pos;
			startPos.y = groundY;
			moveFlower(pos, startPos, 0.0f);
			scale *= 0.995;
			if (scale < 0.01) {
				kill();
				if (spiral) {
					spiral->kill();
					spiral = 0;
				}
			}
			break;
		}
		if (spiral) {
			spiral->pos = pos;
			spiral->pos.y -= 800.0f;
		}
		Object::update();
	}
}
