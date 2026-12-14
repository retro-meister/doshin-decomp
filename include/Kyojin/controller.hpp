#ifndef KYOJIN_CONTROLLER_HPP
#define KYOJIN_CONTROLLER_HPP

class Controller {
public:
	virtual void setRumble(int, int);

	int held;
	int buttons;
	char padC[0x18];
	int stickX;
	int stickY;
};

#endif
