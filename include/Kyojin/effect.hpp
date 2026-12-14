#ifndef KYOJIN_EFFECT_HPP
#define KYOJIN_EFFECT_HPP

#include "Kyojin/material.hpp"
#include "Kyojin/object.hpp"
#include "Kyojin/stateanim.hpp"

class EffectObj;

class EffectAnimator : public StateAnimator<EffectObj> {
public:
	EffectAnimator(EffectObj* owner) : StateAnimator<EffectObj>(owner) {}
#ifdef TARGET_PC
	virtual int getSeq(int anim) { return anim; }
#else
	virtual void* getSeq(int anim) { return (void*)anim; }
#endif
};

class EffectObj : public Object {
public:
	EffectObj();
	virtual void update();
	virtual void draw(Gfx& gfx);

	void go(int type, Vector3& p, float size, int owner);
	void s_end();
	void end()
	{
		mTime = 0;
		mType = 0;
		setShape(0, false);
		flags &= ~OBJ_VISIBLE;
		mAnim.stop();
	}

	bool billboard;
	int mType;
	int mTime;
	int mLife;
	int mFade;
	float mGrow;
	float mMaxFrame;
	bool mFloat;
	Material mMat;
	Material* mMatPtr;
	EffectAnimator mAnim;
	int mOwnerId;
};

class EffectMgr : public Node {
public:
	int update(int type, Vector3& pos, Object* obj, float size);
	int add(int type, Vector3& pos, float size, int owner);
	int start(int type, Vector3& pos, float size, int owner)
	{
		for (int i = 0; i < 64; i++) {
			if (effects[i].mType == 0) {
				effects[i].go(type, pos, size, owner);
				return 1;
			}
		}
		return 0;
	}

	EffectObj effects[64];
};

extern EffectMgr* effMgr;

#endif
