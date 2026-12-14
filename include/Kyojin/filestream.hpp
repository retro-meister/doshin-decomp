#ifndef KYOJIN_FILESTREAM_HPP
#define KYOJIN_FILESTREAM_HPP

#include "Kyojin/stream.hpp"

class MemStream : public Stream {
public:
	MemStream() { _C = 0; }

	virtual int read(void*, int);
	virtual int write(void*, int);
	virtual void skip(int);
	virtual int eof();
	virtual void rewind();
	virtual int getLength();
	virtual int getBuffer();
	virtual void getPos();

	void allocate(int bytes)
	{
		buffer = new unsigned char[bytes];
		length = bytes;
		position = 0;
	}

	int pad14;
	int length;
	int position;
	unsigned char* buffer;
};

struct StreamError {
	int error;
};

struct NoSpaceError : public StreamError {};
struct CorruptError : public StreamError {};

#endif
