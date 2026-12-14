#ifndef KYOJIN_TXTSTREAM_HPP
#define KYOJIN_TXTSTREAM_HPP

#include "Kyojin/stream.hpp"
#include "stdarg.h"

#ifdef TARGET_PC
#include <stdio.h>
#include <stdlib.h>
#else
extern "C" int atoi(const char* str);
extern "C" double atof(const char* str);
extern "C" int vsprintf(char* s, const char* format, va_list arg);
#endif

class TxtStream
{
public:
	TxtStream() { logLevel = 0; }

	virtual int readInt();
	virtual float readFloat();
	virtual int readWord(char* dst, int len);
	virtual void skipLine();
	virtual void skipWS();
	virtual void writeln(char* buf) {}
	virtual void startPrint() {}
	virtual void endPrint() {}

	void printf(const char* format, ...);

	bool isLine(char c)
	{
		return (c == '\r' || c == '\n');
	}

	bool isWS(char c)
	{
		return (c == ' ' || c == '\t' || c == '\r' || c == '\n');
	}

public:
	int logLevel;
	Stream* src;
};

#endif
