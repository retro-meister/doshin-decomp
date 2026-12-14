#ifndef KYOJIN_CONTROLLER_HPP
#define KYOJIN_CONTROLLER_HPP

class Controller {
public:
	Controller()
	{
		_2C = 1;
		buttons = 0;
		_10 = 0;
		held = 0;
		stickY = 0;
		stickX = 0;
		subStickY = 0;
		subStickX = 0;
		_14 = 0;
		_18 = 0;
	}

	virtual void setRumble(int, int) {}

	void reset()
	{
		buttons = 0;
		_10 = 0;
		held = 0;
		stickY = 0;
		stickX = 0;
		subStickY = 0;
		subStickX = 0;
		_14 = 0;
		_18 = 0;
	}

	float getStickX()
	{
		float x = stickX;
		return x;
	}
	float getStickY()
	{
		float y = stickY;
		return y;
	}

	int held;
	int buttons;
	int _C;
	int _10;
	int _14;
	int _18;
	int stickX;
	int stickY;
	int subStickX;
	int subStickY;
	unsigned char _2C;
};

#endif
