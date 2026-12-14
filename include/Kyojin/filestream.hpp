#ifndef KYOJIN_FILESTREAM_HPP
#define KYOJIN_FILESTREAM_HPP

#include "Kyojin/stream.hpp"

class MemStream : public Stream {
public:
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

	int length;
	int position;
	unsigned char* buffer;
};

class FileStream : public Stream {
public:
	virtual int syncRead();
	virtual bool checkRead();
	virtual void writeBytes(int, void*, int);
	virtual void readBytes(int, void*, int);
	virtual bool readBytesASync(int, void*, int);
	virtual void* getFileInfo();
	virtual char* getFilename();
	virtual void setCallback(void (*)(int), int);

	MemStream contents;
};

struct StreamError {
	int error;
};

struct NoSpaceError : public StreamError {};
struct CorruptError : public StreamError {
	CorruptError() {}
	explicit CorruptError(int errorCode) { error = errorCode; }
};

#endif
