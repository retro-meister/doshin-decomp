#include <string.h>
#include "Kyojin/sys.hpp"
#include "Kyojin/filehandler.hpp"
#include "Kyojin/filestream.hpp"
#include "Kyojin/texture.hpp"
#include "Kyojin/txtstream.hpp"

Sys* sys;

void FileHandler::init(char* name)
{
	filename = name;
	numSections = 0;
	comment1[0] = 0;
	comment2[0] = 0;
	iconTex = 0;
	cardID = 0;
}

void FileHandler::addSection(int size)
{
	if (size & 0x1fff) {
		sys->getLog(1)->printf("Bad section size");
	}
	if (numSections < 8) {
		sectionSizes[numSections] = size;
		sectionValid[numSections] = false;
		numSections++;
	}
}

void FileHandler::setBanner(char* c1, char* c2, Texture* tex)
{
	if (!(c1 && c2 && tex)) {
#ifdef VERSION_PAL
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "sys.cpp", 43, "c1 && c2 && tex");
#else
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "sys.cpp", 34, "c1 && c2 && tex");
#endif
	}
	strcpy(comment1, c1);
	strcpy(comment2, c2);
	iconTex = tex;
}

int FileHandler::getTotalSize()
{
	int total = 0;
	for (int i = 0; i < numSections; i++) {
		total += sectionSizes[i];
	}
	return total;
}

int FileHandler::getSectionSize(int sec)
{
	return sectionSizes[sec] - 4;
}

bool FileHandler::getSectionCheck(int sec)
{
	return sectionValid[sec];
}

bool FileHandler::erase()
{
	sys->deleteCardFile(filename);
	for (int i = 0; i < 8; i++) {
		sectionValid[i] = false;
	}
	return true;
}

int FileHandler::bannerSize()
{
	return 0x840;
}

void FileHandler::skipBanner(Stream& s)
{
	s.skip(0x840);
}

void FileHandler::writeBanner(Stream& s)
{
	char buf[64];
	strcpy(buf, comment1);
	strcpy(buf + 32, comment2);
	s.write(buf, 64);
	if (!iconTex) {
#ifdef VERSION_PAL
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "sys.cpp", 104, "iconTex");
#else
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "sys.cpp", 95, "iconTex");
#endif
	}
	iconTex->write(s);
}

bool FileHandler::exists()
{
	try {
		Stream* s = sys->openCardFile(filename, 'r');
		if (s) {
			cardID = sys->getCardID(0);
			s->close();
			return true;
		}
	} catch (StreamError e) {
		sys->getLog(0)->printf("Cardfile exists error: %d\n", e.error);
	}
	return false;
}

bool FileHandler::create()
{
	int total = getTotalSize();
	sys->getLog(0)->printf("Creating %s (%dk)\n", filename, total / 1024);
	try {
		int total2 = getTotalSize();
		Stream* s = sys->createCardFile(filename, total2);
		if (s) {
			cardID = sys->getCardID(0);
			sys->setCardFileOffsets(0, 64);
			for (int i = 0; i < numSections; i++) {
				sys->getLog(0)->printf("Creating section %d of %s\n", i, filename);
				s->resetChecksum();
				int start = s->getPos();
				if (i == 0) {
					writeSection(*s, i);
				}
				int end = s->getPos();
				int pad = sectionSizes[i] - 4 - (end - start);
				if (pad < 0) {
					sys->getLog(1)->printf("Section overflow: %d,%d", start, end);
				}
				while (pad--) {
					s->writeByte(0);
				}
				int chk = s->getChecksum();
				if (i != 0) {
					chk = 0;
				}
				s->writeInt(chk);
			}
			s->close();
			return true;
		}
		return false;
	} catch (StreamError e) {
		sys->getLog(0)->printf("Error (%d)\n", e.error);
	}
	return false;
}

bool FileHandler::loadSection(void* buf, int len, int sec)
{
	MemStream ms(buf, len);
	try {
		readSection(ms, sec);
		return true;
	} catch (StreamError e) {
		sys->getLog(1)->printf("RAM load error: %d\n", e.error);
	}
	return false;
}

bool FileHandler::saveSection(void* buf, int len, int sec)
{
	MemStream ms(buf, len);
	try {
		writeSection(ms, sec);
		return true;
	} catch (StreamError e) {
		sys->getLog(1)->printf("RAM save error: %d\n", e.error);
	}
	return false;
}

bool FileHandler::check()
{
	sys->getLog(0)->printf("File check\n");
	try {
		Stream* s = sys->openCardFile(filename, 'r');
		if (s) {
			cardID = sys->getCardID(0);
			for (int i = 0; i < numSections; i++) {
				s->resetChecksum();
				int n = sectionSizes[i] - 4;
				while (n--) {
					s->readByte();
				}
				long calc = s->getChecksum();
				int stored = s->readInt();
				sectionValid[i] = (calc == stored);
				sys->getLog(0)->printf("Section %d : ", i);
				if (sectionValid[i]) {
					sys->getLog(0)->printf("OK\n");
				} else {
#ifdef VERSION_PAL
					sys->getLog(0)->printf("BAD (%x/%x)\n", stored, calc);
#else
					sys->getLog(0)->printf("BAD\n");
#endif
				}
			}
			s->close();
			return sectionValid[0];
		}
	} catch (StreamError e) {
		char pad[4];
		sys->getLog(0)->printf("Cardfile check error: %d\n", e.error);
	}
	return false;
}

bool FileHandler::loadSection(int sec)
{
	char pad[64];
	try {
		Stream* s = sys->openCardFile(filename, 'r');
		if (s) {
			for (int i = 0; i < sec; i++) {
				s->skip(getSectionSize(i) + 4);
			}
			sys->getLog(0)->printf("Reading section %d from %s\n", sec, filename);
			s->resetChecksum();
			int start = s->getPos();
			readSection(*s, sec);
			int end = s->getPos();
			int remaining = sectionSizes[sec] - 4 - (end - start);
			s->skip(remaining);
			long calc = s->getChecksum();
			int stored = s->readInt();
			s->close();
			return true;
		}
	} catch (CorruptError e) {
		sys->getLog(0)->printf("Corrupt/Out of date Data\n");
	} catch (StreamError e) {
		char pad[4];
		sys->getLog(0)->printf("%s Error: %d\n", filename, e.error);
	}
	return false;
}

bool FileHandler::saveSection(int sec)
{
	for (;;) {
		try {
			Stream* s = sys->openCardFile(filename, 'w');
			if (!s) {
				continue;
			}
			for (int i = 0; i < sec; i++) {
				s->skip(getSectionSize(i) + 4);
			}
			sys->getLog(0)->printf("Writing section %d to %s\n", sec, filename);
			s->resetChecksum();
			int start = s->getPos();
			writeSection(*s, sec);
			int end = s->getPos();
			int pad = sectionSizes[sec] - 4 - (end - start);
			if (pad < 0) {
				sys->getLog(1)->printf("Section overflow: %d,%d", start, end);
			}
			while (pad--) {
				s->writeByte(0);
			}
			long checksum = s->getChecksum();
			s->writeInt(checksum);
			s->flush();
			s->close();
			sectionValid[sec] = true;
			return true;
		} catch (NoFileError& e) {
			sys->getLog(0)->printf("No file.\n");
			break;
		} catch (NoSpaceError e) {
			sys->getLog(0)->printf("Card full\n");
			break;
		} catch (NotReadyError e) {
			sys->getLog(0)->printf("Insert card\n");
			break;
		} catch (StreamError e) {
			char pad[4];
			sys->getLog(0)->printf("%s Error: %d\n", filename, e.error);
			break;
		}
	}
	return false;
}

void FileStream::init(int len)
{
	if (len) {
		contents.allocate(len);
	} else {
		contents.buffer = 0;
		contents.length = 0;
		contents.position = 0;
	}
	mode = 0;
	rewind();
}

void FileStream::rewind()
{
	contents.rewind();
	pos = 0;
	readSize = 0;
	writePos = 0;
}

void FileStream::skip(int count)
{
	pos += count;
	contents.rewind();
	readSize = 0;
	writePos += count;
}

bool FileStream::eof()
{
	return pos >= getLength();
}

int FileStream::read(void* dest, int count)
{
	if (!contents.length) {
#ifdef VERSION_PAL
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "sys.cpp", 385, "memBuf.len");
#else
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "sys.cpp", 376, "memBuf.len");
#endif
	}
	mode = 2;
	int total;
	unsigned char* p = (unsigned char*)dest;
	total = 0;
	while (count) {
		if (!readSize) {
			if (eof()) {
				return total;
			}
			contents.rewind();
			readSize = getLength() - pos;
			readSize = (readSize + 31) & ~31;
			if (readSize > contents.length) {
				readSize = contents.length;
			}
			readBytes(pos, contents.buffer, readSize);
		}
		int n = count;
		if (contents.position + count > readSize) {
			n = readSize - contents.position;
		}
		if (!n) {
			return total;
		}
		contents.read(p, n);
		addChecksum(p, n);
		p += n;
		pos += n;
		count -= n;
		total += n;
		if (contents.eof()) {
			readSize = 0;
		}
	}
	mode = 0;
	return total;
}

int FileStream::write(void* src, int count)
{
	if (!contents.length) {
#ifdef VERSION_PAL
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "sys.cpp", 430, "memBuf.len");
#else
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "sys.cpp", 421, "memBuf.len");
#endif
	}
	mode = 3;
	int total;
	unsigned char* p = (unsigned char*)src;
	total = 0;
	while (count) {
		int n = count;
		if (contents.position + count > contents.length) {
			n = contents.length - contents.position;
		}
		contents.write(p, n);
		addChecksum(p, n);
		count -= n;
		pos += n;
		p += n;
		total += n;
		if (contents.eof()) {
			flush();
		}
	}
	mode = 0;
	return total;
}

void FileStream::flush()
{
	if (contents.position) {
		writeBytes(writePos, contents.buffer, contents.position);
		writePos += contents.position;
		contents.rewind();
	}
}
