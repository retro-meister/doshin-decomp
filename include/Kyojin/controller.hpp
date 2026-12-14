#ifndef KYOJIN_CONTROLLER_HPP
#define KYOJIN_CONTROLLER_HPP

enum Button {
	BTN_UP = 0x1,
	BTN_DOWN = 0x2,
	BTN_LEFT = 0x4,
	BTN_RIGHT = 0x8,
	BTN_A = 0x10,
	BTN_B = 0x20,
	BTN_X = 0x40,
	BTN_Y = 0x80,
	BTN_L = 0x100,
	BTN_R = 0x200,
	BTN_Z = 0x400,
	BTN_START = 0x800,
	BTN_STICK_LEFT = 0x1000,
	BTN_STICK_RIGHT = 0x2000,
	BTN_STICK_UP = 0x4000,
	BTN_STICK_DOWN = 0x8000,
};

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
