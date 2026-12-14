#ifndef KYOJIN_ARAMSTREAM_HPP
#define KYOJIN_ARAMSTREAM_HPP

#include "Kyojin/stream.hpp"

class ARAMStream : public Stream {
public:
	ARAMStream(unsigned int address, unsigned int size);
	virtual bool newData(int);
	virtual void rewind();
	virtual int getLength();
	virtual int getBuffer();

	unsigned int base;
	unsigned int position;
	unsigned int length;
	unsigned char* buffer;
};

#endif
