#include "Kyojin/txtstream.hpp"
#include "Kyojin/sys.hpp"

static char tmp[32];

int TxtStream::readInt()
{
	readWord(tmp, 32);
	return atoi(tmp);
}

float TxtStream::readFloat()
{
	readWord(tmp, 32);
	return atof(tmp);
}

int TxtStream::readWord(char* dst, int len)
{
	char* p = dst;
	int i;
	for (i = 0; i < len; i++, p++) {
		char c = src->readByte();
		if (isWS(c)) {
			break;
		}
		*p = c;
	}
	dst[i] = 0;
	return i;
}

void TxtStream::skipWS()
{
	while (isWS(src->readByte())) {
	}
	src->skip(-1);
}

void TxtStream::skipLine()
{
	while (!isLine(src->readByte())) {
	}
}

void TxtStream::printf(const char* format, ...)
{
	va_list args;
	char buf[256];
	startPrint();
	va_start(args, format);
	vsprintf(buf, format, args);
	writeln(buf);
	endPrint();
}

void txtStreamAssert(char* msg)
{
	sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "txtstream.cpp", 0, msg);
}
