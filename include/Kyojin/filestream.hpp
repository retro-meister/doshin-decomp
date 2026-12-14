#ifndef KYOJIN_FILESTREAM_HPP
#define KYOJIN_FILESTREAM_HPP

#include "Kyojin/stream.hpp"

#include <string.h>

class MemStream : public Stream {
public:
	virtual int read(void* dest, int count)
	{
		memcpy(dest, buffer + position, count);
		position += count;
		_8 += count;
		return count;
	}
	virtual int write(void* source, int count)
	{
		memcpy(buffer + position, source, count);
		position += count;
		_4 += count;
		return count;
	}
	virtual void skip(int count) { position += count; }
	virtual int eof() { return position >= length; }
	virtual void rewind() { position = 0; }
	virtual int getLength() { return length - position; }
	virtual int getBuffer() { return reinterpret_cast<int>(buffer + position); }
	virtual void getPos() {}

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

struct NoSpaceError : public StreamError {
	NoSpaceError() {}
	explicit NoSpaceError(int errorCode) { error = errorCode; }
};
struct CorruptError : public StreamError {
	CorruptError() {}
	explicit CorruptError(int errorCode) { error = errorCode; }
};

#endif
