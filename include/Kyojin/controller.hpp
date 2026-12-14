#ifndef KYOJIN_CONTROLLER_HPP
#define KYOJIN_CONTROLLER_HPP

class Controller {
public:
	Controller()
	{
		rumbleEnabled = 1;
		buttons = 0;
		prevHeld = 0;
		held = 0;
		stickY = 0;
		stickX = 0;
		subStickY = 0;
		subStickX = 0;
		repeatButtons = 0;
		repeatTimer = 0;
	}

	virtual void setRumble(int, int) {}

	void reset()
	{
		buttons = 0;
		prevHeld = 0;
		held = 0;
		stickY = 0;
		stickX = 0;
		subStickY = 0;
		subStickX = 0;
		repeatButtons = 0;
		repeatTimer = 0;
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
	int released;
	int prevHeld;
	int repeatButtons;
	int repeatTimer;
	int stickX;
	int stickY;
	int subStickX;
	int subStickY;
	unsigned char rumbleEnabled;
};

#endif
