#ifndef KYOJIN_ARAMSTREAM_HPP
#define KYOJIN_ARAMSTREAM_HPP

#include "Kyojin/stream.hpp"

class ARAMStream : public Stream {
public:
	ARAMStream(unsigned int address, unsigned int size);
	virtual int getBuffer();
	virtual int getLength();
	virtual void rewind();
	virtual bool newData(int);

	unsigned int base;
	unsigned int position;
	unsigned int length;
	unsigned char* buffer;
};

#endif
