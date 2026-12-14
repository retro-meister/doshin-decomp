#ifndef KYOJIN_ARAMSTREAM_HPP
#define KYOJIN_ARAMSTREAM_HPP

#include "Kyojin/stream.hpp"
#ifdef TARGET_PC
#include "pc_heap.hpp"
#endif

class ARAMStream : public Stream {
public:
#ifdef TARGET_PC
	DOSHIN_HEAP_OBJECT
#endif
	ARAMStream(unsigned int address, unsigned int size);
#ifdef TARGET_PC
	virtual void* getBuffer();
#else
	virtual int getBuffer();
#endif
	virtual int getLength();
	virtual void rewind();
	virtual bool newData(int);

	unsigned int base;
	unsigned int position;
	unsigned int length;
	unsigned char* buffer;
};

#endif
