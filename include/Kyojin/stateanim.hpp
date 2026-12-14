#ifndef KYOJIN_STATEANIM_HPP
#define KYOJIN_STATEANIM_HPP

#include "Kyojin/anim.hpp"
#include "Kyojin/shape.hpp"

template <class T>
class StateAnimator : public Animator {
public:
	typedef void (T::*State)();

	StateAnimator(T* o)
	{
		owner = o;
		state = next = 0;
	}

	void setState(State s) { state = s; }
	void setNext(State s) { next = s; }

	virtual void stop()
	{
		Animator::stop();
		state = next = 0;
	}
	virtual void stopAnim() { Animator::stop(); }
	virtual void eventEnd()
	{
		if (next) {
			state = next;
		}
		next = 0;
		eventTick();
	}
	virtual void eventTick()
	{
		if (state) {
			(owner->*state)();
		}
	}
	virtual int getNumFrames(int n)
	{
		int seq = (int)getSeq(n);
		return owner->shape ? owner->shape->numFrames(seq) : 0;
	}

	State state;
	State next;
	T* owner;
};

#endif
