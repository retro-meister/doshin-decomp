#ifndef KYOJIN_CONTROLLER_HPP
#define KYOJIN_CONTROLLER_HPP

class Controller {
public:
	virtual void setRumble(int, int);

	int pad4;
	int buttons;
};

#endif
