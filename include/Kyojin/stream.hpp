#ifndef KYOJIN_STREAM_HPP
#define KYOJIN_STREAM_HPP

#ifdef TARGET_PC
#include <bit>
#endif

class Stream {
#ifdef TARGET_PC
	template <typename T>
	static void swapEndian(T& value)
	{
		if constexpr (std::endian::native == std::endian::little) {
			auto* bytes = reinterpret_cast<unsigned char*>(&value);
			for (unsigned i = 0; i < sizeof(T) / 2; ++i) {
				unsigned char tmp = bytes[i];
				bytes[i] = bytes[sizeof(T) - 1 - i];
				bytes[sizeof(T) - 1 - i] = tmp;
			}
		}
	}
#endif
public:
#ifdef TARGET_PC
	Stream() : bytesWritten(0), bytesRead(0), unused(0), checksum(0) {}
#else
	Stream() { unused = 0; }
#endif
	virtual char readByte()
	{
		char value;
		read(&value, sizeof(char));
		return value;
	}
	virtual int readInt()
	{
		int value;
		read(&value, sizeof(int));
#ifdef TARGET_PC
		swapEndian(value);
#endif
		return value;
	}
	virtual float readFloat()
	{
		float value;
		read(&value, sizeof(float));
#ifdef TARGET_PC
		swapEndian(value);
#endif
		return value;
	}
	virtual short readShort()
	{
		short value;
		read(&value, sizeof(short));
#ifdef TARGET_PC
		swapEndian(value);
#endif
		return value;
	}
	virtual void writeByte(char value)
	{
		write(&value, sizeof(char));
	}
	virtual void writeInt(int value)
	{
#ifdef TARGET_PC
		swapEndian(value);
#endif
		write(&value, sizeof(int));
	}
	virtual void writeFloat(float value)
	{
#ifdef TARGET_PC
		swapEndian(value);
#endif
		write(&value, sizeof(float));	
	}
	virtual void writeShort(short value) 
	{
#ifdef TARGET_PC
		swapEndian(value);
#endif
		write(&value, sizeof(short));
	}
	virtual int read(void* buf, int size) { return 0; }
	virtual int write(void* buf, int size) { return 0; }
	virtual void skip(int count);
	virtual void seekTo(int count)
	{
		rewind();
		skip(count);
	}
	virtual bool eof() { return false; }
	virtual void rewind() {}
	virtual void close() {}
	virtual void flush() {}
	virtual int getLength() { return 0; }
#ifdef TARGET_PC
	virtual void* getBuffer() { return nullptr; }
#else
	virtual int getBuffer() { return 0; }
#endif
	virtual void resetChecksum() { checksum = 0; }
#ifdef TARGET_PC
	virtual int getChecksum() { return ~checksum; }
#else
	virtual long getChecksum() { return ~checksum; }
#endif
	virtual bool newData(int) { return false; }
	virtual int getPos();

	void addChecksum(void* buf, int len);

public:
	int bytesWritten;
	int bytesRead;
	int unused;
#ifdef TARGET_PC
	unsigned int checksum;
#else
	long checksum;
#endif
};

#endif
