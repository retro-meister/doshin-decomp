#ifndef KYOJIN_HIODEV_HPP
#define KYOJIN_HIODEV_HPP

class HIODevice;
extern HIODevice hio;

class HIODevice {
public:
	int write(int port, void* data, int size);
	int read(int port, void* data, int size);
	void flush();
};

#endif
