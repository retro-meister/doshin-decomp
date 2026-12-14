#ifndef KYOJIN_ANIM_HPP
#define KYOJIN_ANIM_HPP

class Animator {
public:
	float mFrame;
	float mSpeed;
	int mAnim;
	int mNumFrames;

	Animator();
	virtual void* getSeq(int anim) { return (void*)anim; }
	virtual int getNumFrames(int) { return 0; }
	virtual void update();
	virtual void stop();
	virtual void eventStart() {}
	virtual void eventTick() {}
	virtual void eventEnd() {}

	void start(int anim, float speed);
	void play(int anim, float speed);
	void setAnim(int anim);
};

#endif
