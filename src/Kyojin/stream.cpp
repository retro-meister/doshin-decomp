#include "Kyojin/stream.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/txtstream.hpp"

void Stream::skip(int count)
{
	while (count--) {
		readByte();
	}
}

void Stream::getPos()
{
	sys->getLog(1)->printf("Stream can`t getPos");
}

void Stream::addChecksum(void* buf, int len)
{
	unsigned char* p = (unsigned char*)buf;
	for (int i = 0; i < len; i++) {
		checksum += p[i];
	}
}
