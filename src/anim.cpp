#include "Kyojin/anim.hpp"

Animator::Animator()
{
	stop();
}

void Animator::start(int anim, float speed)
{
	mSpeed = speed;
	mAnim = anim;
	mNumFrames = getNumFrames(mAnim);
	if (speed < 0.0f) {
		mFrame = mNumFrames - 1;
	} else {
		mFrame = 0.0f;
	}
	eventStart();
}

void Animator::stop()
{
	mAnim = -1;
	mNumFrames = 0;
}

void Animator::play(int anim, float speed)
{
	if (mAnim != anim) {
		mSpeed = speed;
		mAnim = anim;
		mNumFrames = getNumFrames(mAnim);
		if (speed < 0.0f) {
			mFrame = mNumFrames - 1;
		} else {
			mFrame = 0.0f;
		}
		eventStart();
	}
	mSpeed = speed;
}

void Animator::setAnim(int anim)
{
	mAnim = anim;
}

void Animator::update()
{
	eventTick();
	if (mAnim < 0) {
		return;
	}
	mFrame += mSpeed;
	if (mFrame < 0.0f) {
		mFrame += mNumFrames;
		eventEnd();
	} else if (mFrame >= mNumFrames) {
		mFrame -= mNumFrames;
		eventEnd();
	}
}
