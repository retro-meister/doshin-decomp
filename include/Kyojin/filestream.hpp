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
	virtual int getBuffer() { return reinterpret_cast<int>(buffer + position); }
	virtual void skip(int count) { position += count; }
	virtual bool eof() { return position >= length; }
	virtual void rewind() { position = 0; }
	virtual int getLength() { return length - position; }
	virtual int getPos() { return position; }

	MemStream() {}
	MemStream(void* buf, int len)
	{
		buffer = (unsigned char*)buf;
		length = len;
		position = 0;
	}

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
	FileStream() { mode = 4; }

	virtual int read(void*, int);
	virtual int write(void*, int);
	virtual void skip(int);
	virtual bool eof();
	virtual void rewind();
	virtual void flush();
	virtual int getLength() = 0;
	virtual int syncRead() { return 0; }
	virtual bool checkRead() { return false; }
	virtual int getPos() { return pos; }
	virtual void writeBytes(int, void*, int) = 0;
	virtual void readBytes(int, void*, int) = 0;
	virtual bool readBytesASync(int, void*, int) { return false; }
	virtual void* getFileInfo() = 0;
	virtual char* getFilename() = 0;
	virtual void setCallback(void (*)(int), int) {}

	void init(int);

	MemStream contents;
	int pos;
	int mode;
	int readSize;
	int writePos;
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
struct NotReadyError : public StreamError {
	NotReadyError() {}
	explicit NotReadyError(int errorCode) { error = errorCode; }
};
struct NoFileError : public StreamError {
	NoFileError() {}
	explicit NoFileError(int errorCode) { error = errorCode; }
};
struct BusyError : public StreamError {
	BusyError() {}
	explicit BusyError(int errorCode) { error = errorCode; }
};

#endif
