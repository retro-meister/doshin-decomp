#include "Kyojin/musyxmgr.hpp"
#ifdef TARGET_PC
#include "audio.h"
#include "pc_platform.h"

struct AudioLock {
	AudioLock() { pcAudioLock(); }
	~AudioLock() { pcAudioUnlock(); }
};
#endif

#include "Kyojin/aramstream.hpp"
#include "Kyojin/camera.hpp"
#include "Kyojin/object.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/txtstream.hpp"

#include <dolphin/ar.h>
#include <dolphin/os.h>
#include <musyx/musyx.h>
#include <string.h>


struct DSPHeader {
	unsigned int sampleCount;
	unsigned int nibbleCount;
	unsigned int rate;
	unsigned short looped;
	unsigned short format;
	unsigned int loopStart;
	unsigned int loopEnd;
	unsigned int current;
	SND_ADPCMSTREAM_INFO adpcm;
	unsigned short pad3C[18];
};

#ifdef VERSION_PAL
static const float maxDistance = 4500.0f;
static const int fadeStep = 16;
static const int streamFlags = SND_STREAM_ADPCM | SND_STREAM_INACTIVE | SND_STREAM_MANUALARAMUPD;
static const int bg2012Volume = 80;
#else
static const float maxDistance = 7000.0f;
static const int fadeStep = 8;
#ifdef TARGET_PC
static const int streamFlags = SND_STREAM_ADPCM | SND_STREAM_INACTIVE | SND_STREAM_MANUALARAMUPD;
#else
static const int streamFlags = SND_STREAM_ADPCM;
#endif
static const int bg2012Volume = 127;
#endif

static int _aramPtr = 0x4500;

inline bool ARAMStream::newData(int bytes)
{
#ifdef TARGET_PC
	memcpy(static_cast<u8*>(ARGetStorageAddress()) + base + position, buffer, bytes);
#else
	ARStartDMAWrite(reinterpret_cast<unsigned int>(buffer), base + position, bytes);
#endif
	position += bytes;
	return position < length;
}

inline void ARAMStream::rewind()
{
	position = 0;
}

inline int ARAMStream::getLength()
{
	return 1024;
}

#ifdef TARGET_PC
inline void* ARAMStream::getBuffer()
{
	return buffer;
}
#else
inline int ARAMStream::getBuffer()
{
	return reinterpret_cast<int>(buffer);
}
#endif

inline ARAMStream::ARAMStream(unsigned int address, unsigned int size)
{
	base = address;
	length = size;
	position = 0;
#ifdef TARGET_PC
	buffer = doshin_array<unsigned char>(1024);
#else
	buffer = new unsigned char[1024];
#endif
}

#ifdef TARGET_PC
static void* sndAlloc(size_t size)
#else
static void* sndAlloc(unsigned long size)
#endif
{
#ifdef TARGET_PC
	return doshin_array<unsigned char>(size);
#else
	return new unsigned char[size];
#endif
}

static void sndFree(void* ptr)
{
#ifdef TARGET_PC
	doshin_free(ptr);
#else
	::operator delete(ptr);
#endif
}

inline void SndGroup::play(int vol, int balance)
{
	if (sndFXCheck(voice) == SND_ID_ERROR)
		voice = sndFXStartEx(effectID, 127, 64, 0);
	if (voice != SND_ID_ERROR) {
		sndFXVolume(voice, vol);
		sndFXPanning(voice, balance);
	}
}

static inline void playGroupImmediately(SndGroup& group, float gain, int pan)
{
	group.fading = false;
	int volume = 127.0f * gain;
#ifdef TARGET_PC
	group.volume = volume;
#endif
	group.play(volume, pan);
}

inline void SndGroup::update()
{
	if (volume < targetVolume) {
		if ((volume += fadeIn) > targetVolume)
			volume = targetVolume;
	}
	if (volume > targetVolume) {
		if ((volume += fadeOut) < targetVolume)
			volume = targetVolume;
	}
	play(volume, pan);
	if (targetVolume)
		targetVolume--;
}

inline void SndStream::close()
{
	if (file) {
		file->close();
		file = 0;
	}
	if (volumeFile) {
		volumeFile->close();
		volumeFile = 0;
	}
}

inline void SndStream::deactivate()
{
#ifdef TARGET_PC
	AudioLock lock;
	readPending = false;
#endif
	state = Idle;
	sndStreamDeactivate(stream);
#ifdef TARGET_PC
	OSReport("Stream deactivate\n");
#else
	sys->getLog(0)->printf("Stream deactivate\n");
#endif
}

inline void SndStream::mix(int vol)
{
	sndStreamMixParameterEx(stream, vol, pan, 0, 0, 0);
}

inline void SndStream::stop(bool immediate)
{
#ifdef TARGET_PC
	AudioLock lock;
	if (state == HeaderPending || state == BufferPending || state == BufferReady || volume == 0)
		immediate = true;
#endif
	if (state != Idle) {
		if (immediate) {
			sndStreamMixParameterEx(stream, 0, 0, 0, 0, 0);
			deactivate();
		} else {
			state = FadingOut;
		}
	}
}

inline void SndStream::start()
{
	mix(targetVolume);
	sndStreamFrq(stream, header->rate);
	sndStreamADPCMParameter(stream, &header->adpcm);
	sndStreamARAMUpdate(stream, 0, samples, 0, 0);
	writeHalf = 0;
	state = Playing;
	sndStreamActivate(stream);
	sys->getLog(0)->printf("Stream Activate\n");
	startFrame = sys->frame;
}

void MusyxMgr::update()
{
#ifdef TARGET_PC
	{
		AudioLock lock;
		for (int i = 0; i < 3; ++i) {
			if (streams[i].readPending && streams[i].file->checkRead()) {
				streams[i].readPending = false;
				SndStream::readCallback(i);
			}
		}
	}
#endif
	if (!paused) {
		for (int i = 1; i < 20; i++) {
			if (groups[i].fading)
				groups[i].update();
		}
	}
}

void MusyxMgr::init()
{
	paused = false;
	environmentGroup = 0;
	environmentStream = 0;
	stereo = true;
#ifdef TARGET_PC
	for (auto& effect : effects)
		effect = SND_ID_ERROR;
#endif
	SND_HOOKS hooks = {sndAlloc, sndFree};
	sndSetHooks(&hooks);
	sndInit(64, 0, 60, 1, 0, 0xffbb00);

	for (int i = 0; i < 3; i++)
		streams[i].init();

	sys->changeDir("/doshin/audio/sfx");
	groups[0].load(0, 0, "ysfx");
	sys->changeDir("/doshin/audio/bgm");
	groups[1].load(1, 198, "bg0001l");
	groups[2].load(2, 199, "bg0001r");
	groups[3].load(3, 200, "bg2001");
	groups[4].load(4, 201, "bg2002");
	groups[5].load(5, 202, "bg2003");
	groups[6].load(6, 203, "bg2004");
	groups[7].load(7, 204, "bg2005");
	groups[8].load(8, 205, "bg2006");
	groups[9].load(10, 207, "bg2008");
	groups[10].load(11, 208, "bg2009");
	groups[12].load(13, 210, "bg3015");
	groups[11].load(14, 211, "bg3017");
	groups[13].load(12, 209, "bg2014");
	sys->changeDir("/doshin/audio/ev");
	groups[14].load(16, 213, "ev0002l");
	groups[15].load(17, 214, "ev0002r");
	groups[18].load(23, 220, "ev0007l");
	groups[19].load(24, 221, "ev0007r");
	groups[16].load(25, 222, "ev0012l");
	groups[17].load(26, 223, "ev0012r");
	OSReport("%dk of ARAM used\n", _aramPtr / 1024);
	if (_aramPtr > 0xffbb00)
		sys->getLog(1)->printf("ARAM overflow");
	sndVolume(127, 0, 255);

	groups[3].fadeIn = fadeStep;
	groups[3].fadeOut = -fadeStep;
	groups[4].fadeIn = fadeStep;
	groups[4].fadeOut = -fadeStep;
	groups[5].fadeIn = fadeStep;
	groups[5].fadeOut = -fadeStep;
	groups[6].fadeIn = fadeStep;
	groups[6].fadeOut = -fadeStep;
	groups[7].fadeIn = fadeStep;
	groups[7].fadeOut = -fadeStep;
	groups[8].fadeIn = fadeStep;
	groups[8].fadeOut = -fadeStep;
	groups[9].fadeIn = fadeStep;
	groups[9].fadeOut = -fadeStep;
	groups[10].fadeIn = fadeStep;
	groups[10].fadeOut = -fadeStep;
	groups[11].fadeIn = fadeStep;
	groups[11].fadeOut = -fadeStep;
	groups[12].fadeIn = fadeStep;
	groups[12].fadeOut = -fadeStep;
	groups[13].fading = false;
	groups[13].pan = 64;

	groups[1].pan = 0;
	groups[2].pan = 127;
	groups[1].fading = false;
	groups[2].fading = false;
	groups[14].pan = 0;
	groups[14].fadeIn = 2;
	groups[14].fadeOut = -2;
	groups[15].pan = 127;
	groups[15].fadeIn = 2;
	groups[15].fadeOut = -2;
	groups[18].pan = 0;
	groups[18].fadeIn = 4;
	groups[18].fadeOut = -1;
	groups[19].pan = 127;
	groups[19].fadeIn = 4;
	groups[19].fadeOut = -1;
	groups[16].pan = 0;
	groups[16].fadeIn = 127;
	groups[16].fadeOut = -127;
	groups[17].pan = 127;
	groups[17].fadeIn = 127;
	groups[17].fadeOut = -127;
}

static void checkSndStreamFile(FileStream* file);

void SndStream::readCallback(int user)
{
#ifdef TARGET_PC
	SndStream* s = &sndMgr->streams[user];
#else
	SndStream* s = reinterpret_cast<SndStream*>(user);
#endif
	switch (s->state) {
	case HeaderPending: {
#ifdef TARGET_PC
		pcReadDspHeader(s->header, &s->header->rate, s->header->adpcm.coefTab);
#endif
		s->state = BufferPending;
		checkSndStreamFile(s->file);
		s->writeHalf = 1;
		s->startOffset = 96;
#ifdef TARGET_PC
		s->fileBytes = OSRoundUp32B(s->file->getLength());
#else
		s->fileBytes = s->file->getLength();
#endif
		s->position = s->startOffset;
		int bytes = s->bufLen;
#ifdef TARGET_PC
		if (bytes + s->position > s->fileBytes)
			bytes = s->fileBytes - s->position;
		s->readPending = true;
#else
		if (bytes + s->position > s->file->getLength())
			bytes = (s->file->getLength() - s->position) & ~31;
#endif
		s->file->readBytesASync(s->position, s->buf, bytes);
		s->position += bytes;
		break;
	}
	case BufferPending:
		if (s->partner) {
#ifdef TARGET_PC
			s->state = BufferReady;
			if (s->partner->state == BufferReady) {
#else
			if (s->partner->state == BufferPending) {
#endif
				s->start();
				s->partner->start();
			}
		} else {
			s->start();
		}
		break;
	case Playing:
	case FadingOut:
	case Paused:
		sndStreamARAMUpdate(s->stream, s->writeHalf ? 0 : s->halfSamples, s->halfSamples, 0, 0);
		break;
	default:
		break;
	}
}

static inline SndStream::State streamState(const SndStream::State& state)
{
	return state;
}

#ifdef TARGET_PC
u32 SndStream::updateCallback(void*, u32 len1, void*, u32 len2, u32 user)
{
	SndStream* s = &sndMgr->streams[user];
	u32 result = s->halfSamples;
#else
unsigned long SndStream::updateCallback(void*, unsigned long len1, void*, unsigned long len2, unsigned long user)
{
	SndStream* s = reinterpret_cast<SndStream*>(user);
	unsigned long result = s->halfSamples;
#endif
	if (!s->file)
		return 0;
#ifdef TARGET_PC
	switch (s->state) {
#else
	switch (reinterpret_cast<SndStream*>(user)->state) {
#endif
	case BufferPending:
		break;
	case Draining:
		if (len1 + len2 >= result)
			s->deactivate();
		return 0;
	case Playing:
	case FadingOut:
	case Paused: {
		if (streamState(s->state) == Paused) {
			s->volume = 0;
			s->mix(s->volume);
		} else if (s->state == FadingOut) {
			s->volume--;
			s->mix(s->volume);
			if (s->volume == 0) {
				s->deactivate();
				return 0;
			}
		} else {
			if (s->volume < s->targetVolume)
				s->volume++;
			s->mix(s->volume);
		}
		if (static_cast<char>(s->buf[s->bufLen]) != 0x69 || static_cast<char>(s->buf[s->bufLen + 1]) != 0x69)
			KYOJIN_LOG_ASSERT("sound.cpp", 301, 292,
			                  "(s->buf[s->bufLen] == 0x69) && (s->buf[s->bufLen+1] == 0x69)");
#ifdef TARGET_PC
		if (s->readPending)
			return 0;
#endif
		if (len1 + len2 < result)
			return 0;

		if (!s->file)
			KYOJIN_LOG_ASSERT("sound.cpp", 306, 297, "s->file");
		int bytes = s->halfBytes;
		if (s->position + bytes > s->fileBytes)
			bytes = (s->fileBytes - s->position) & ~31;
		unsigned char* dst = s->writeHalf ? s->buf + s->halfBytes : s->buf;
		if (bytes > 0) {
			memset(dst, 0, s->halfBytes);
#ifdef TARGET_PC
			s->readPending = true;
#endif
			if (s->file->readBytesASync(s->position, dst, bytes))
				s->position += bytes;
		} else {
			memset(dst, 0, s->halfBytes);
			sndStreamARAMUpdate(s->stream, s->writeHalf ? s->halfSamples : 0, s->halfSamples, 0, 0);
			s->state = Draining;
		}
		s->writeHalf ^= 1;
		break;
	}
	default:
		break;
	}
	return result;
}

void SndStream::init()
{
	file = 0;
	volumeFile = 0;
	state = Idle;
#ifdef TARGET_PC
	volumeBlocks = reinterpret_cast<VolumeBlock*>(doshin_array<unsigned char>(256));
#else
	volumeBlocks = reinterpret_cast<VolumeBlock*>(new unsigned char[256]);
#endif
	volumeBlockCount = 0;
	partner = 0;
	targetVolume = 127;
	volume = 127;
	pan = 64;
	bufLen = 16384;
	samples = bufLen / 8 * 14;
	halfBytes = bufLen / 2;
	halfSamples = samples / 2;
#ifdef TARGET_PC
	header = doshin_array<DSPHeader>(1);
	buf = doshin_array<unsigned char>(bufLen + 4);
#else
	header = new DSPHeader;
	buf = new unsigned char[bufLen + 4];
#endif
	buf[bufLen] = 0x69;
	buf[bufLen + 1] = 0x69;
	sys->getLog(0)->printf("init %d %d\n", bufLen, samples);
	stream = sndStreamAllocEx(255, buf, samples, 0, 0, 64, 0, 0, 0, 0, streamFlags,
#ifdef TARGET_PC
	                          updateCallback, this - sndMgr->streams, 0);
#else
	                          updateCallback, reinterpret_cast<unsigned long>(this), 0);
#endif
	if (stream == SND_ID_ERROR)
		sys->getLog(1)->printf("Cant alloc snd Stream");
}

static void checkSndStreamFile(FileStream* file)
{
	if (!file)
		KYOJIN_LOG_ASSERT("sound.cpp", 426, 417, "file");
}

bool SndStream::getVolState()
{
	if (volumeBlockCount != 0) {
		if (volumeFile && !volumeFile->checkRead())
			return false;
#ifdef TARGET_PC
		if (state != Playing && state != Draining && state != FadingOut)
			return false;
#endif
		int elapsed = sys->frame - startFrame;
#ifdef TARGET_PC
		elapsed = static_cast<int>(static_cast<long long>(elapsed) * header->rate / DOSHIN_HZ);
#else
		elapsed *= header->rate / 60;
#endif
		int total = 0;
		for (int i = 0; i < volumeBlockCount; i++) {
#ifdef TARGET_PC
			total += pcReadAudioWord(&volumeBlocks[i].samples);
#else
			total += volumeBlocks[i].samples;
#endif
			if (total > elapsed)
#ifdef TARGET_PC
				return pcReadAudioWord(&volumeBlocks[i].active) != 0;
#else
				return (bool)volumeBlocks[i].active;
#endif
		}
		return false;
	}
	return false;
}

bool SndStream::open(char* filename, char* volumeName)
{
	if (state != Idle)
		return false;

	close();
	file = static_cast<FileStream*>(sys->openDVDFile(filename, 0));
	sys->getLog(0)->printf("Stream open: %s %s\n", filename, file ? "OK" : "NG");
	if (file) {
#ifdef TARGET_PC
		readPending = true;
		memset(buf, 0, bufLen);
#else
		file->setCallback(readCallback, reinterpret_cast<int>(this));
#endif
		state = HeaderPending;
		file->readBytesASync(0, header, 96);
	} else {
		return false;
	}
	volumeBlockCount = 0;
	if (volumeName) {
		volumeFile = static_cast<FileStream*>(sys->openDVDFile(volumeName, 0));
		if (volumeFile) {
			unsigned int length = volumeFile->getLength();
			if ((int)length > 256)
				length = 256;
			volumeBlockCount = length / 8;
			volumeFile->readBytesASync(0, volumeBlocks, (length + 31) & ~31);
			sys->getLog(0)->printf("%d VolBlocks: %s\n", volumeBlockCount, volumeName);
		}
	}
#ifndef TARGET_PC
#ifdef VERSION_PAL
	memset(buf, 0, bufLen);
#endif
#endif
	return true;
}

void SndGroup::load(int group, int effect, char* name)
{
	groupID = group;
	effectID = effect;
	project = static_cast<FileStream*>(sys->loadDVDFileSync(name, ".pro"))->contents;
	sampleDir = static_cast<FileStream*>(sys->loadDVDFileSync(name, ".sdi"))->contents;
	pool = static_cast<FileStream*>(sys->loadDVDFileSync(name, ".poo"))->contents;
	unsigned char* sample;
	int previousHeap = sys->useHeap(1);
	MemStream& sampleStream = static_cast<FileStream*>(sys->loadDVDFileSync(name, ".sam"))->contents;
	sample = sampleStream.buffer;
	int length = sampleStream.length;
	aramAddress = _aramPtr;
	sampleBytes = length;
	_aramPtr += sampleBytes;
#ifdef TARGET_PC
	if (!pcPushGroup(groupID, project.buffer, project.length, pool.buffer, pool.length,
	                 sampleDir.buffer, sampleDir.length, sample, length))
#else
	if (!sndPushGroup(project.buffer, groupID, sample, sampleDir.buffer, pool.buffer))
#endif
		sys->getLog(1)->printf("Unable to load sound group: %s", name);
#ifdef TARGET_PC
	doshin_free(sample);
#else
	::operator delete(sample);
#endif
	sys->useHeap(previousHeap);
	aram = new ARAMStream(aramAddress, sampleBytes);
	sequence = -1;
	char padding[56];
}

static void enterAudioDirectory()
{
	sys->changeDir("/doshin/audio");
}

SndGroup::SndGroup()
{
	voice = SND_ID_ERROR;
	volume = 0;
	targetVolume = 0;
	pan = 64;
	fading = true;
	fadeIn = 1;
	fadeOut = -1;
}

inline bool MusyxMgr::startStream(int id, char* filename, char* volumeName)
{
	if (!paused) {
		if (streams[id].state != SndStream::Idle)
			return false;
		streams[id].volume = streams[id].targetVolume;
		return streams[id].open(filename, volumeName);
	}
	return false;
}

bool MusyxMgr::playStream(int id, char* filename, char* volumeName)
{
	return startStream(id, filename, volumeName);
}

void MusyxMgr::stopStream(int id, bool immediate)
{
	streams[id].stop(immediate);
}

bool MusyxMgr::setEnvGroup(int group, float gain)
{
	int volume = 110.0f * gain;
	environmentGroup = group;
	if (environmentGroup) {
		groups[environmentGroup].fading = true;
		groups[environmentGroup + 1].fading = true;
		groups[environmentGroup].targetVolume = volume;
		groups[environmentGroup + 1].targetVolume = volume;
	}
	return true;
}

bool MusyxMgr::setEnvStream(int id)
{
#ifdef TARGET_PC
	if (id == environmentStream)
		return true;
	AudioLock lock;
#endif
	if (id != environmentStream) {
		if (environmentStream) {
			streams[1].stop(false);
			streams[2].stop(false);
		}
		char* left;
		char* right;
		switch (id) {
		case 0:
			left = 0;
			right = 0;
			break;
		case 1:
			left = "/doshin/audio/bgm/bg2011l.dsp";
			right = "/doshin/audio/bgm/bg2011r.dsp";
			streams[1].targetVolume = 110;
			streams[2].targetVolume = 110;
			break;
		case 2:
			left = "/doshin/audio/bgm/bg2012l.dsp";
			right = "/doshin/audio/bgm/bg2012r.dsp";
			streams[1].targetVolume = bg2012Volume;
			streams[2].targetVolume = bg2012Volume;
			break;
		}
		if (stereo) {
			streams[1].pan = 0;
			streams[2].pan = 127;
		} else {
			streams[1].pan = 64;
			streams[2].pan = 64;
		}
		streams[1].partner = &streams[2];
		streams[2].partner = &streams[1];
		if (left && !startStream(1, left, 0))
			return false;
		if (right && !startStream(2, right, 0)) {
			streams[1].stop(false);
			return false;
		}
		environmentStream = id;
	}
	return true;
}

void MusyxMgr::setStereo(bool enable)
{
	sndOutputMode(enable ? SND_OUTPUTMODE_STEREO : SND_OUTPUTMODE_MONO);
	stereo = enable;
}

void MusyxMgr::stopAll()
{
	int i;
	for (i = 0; i < 3; i++) {
		streams[i].deactivate();
		streams[i].close();
	}
	for (i = 0; i < 20; i++) {
		SND_VOICEID voice = sndFXCheck(groups[i].voice);
		if (voice != SND_ID_ERROR) {
			sndFXKeyOff(voice);
			groups[i].voice = SND_ID_ERROR;
		}
		groups[i].volume = groups[i].targetVolume = 0;
	}
	for (i = 0; i < 300; i++) {
		SND_VOICEID voice = sndFXCheck(effects[i]);
		if (voice != SND_ID_ERROR) {
			sndFXKeyOff(voice);
			effects[i] = SND_ID_ERROR;
		}
	}
	environmentGroup = 0;
	environmentStream = 0;
	sndSilence();
	sys->getLog(0)->printf("Snd stop\n");
}

void MusyxMgr::pause()
{
#ifdef TARGET_PC
	AudioLock lock;
#endif
	if (!paused) {
		sys->getLog(0)->printf("Snd pause\n");
		paused = true;
		for (int i = 0; i < 3; i++) {
			if (streams[i].state == SndStream::Playing)
				streams[i].state = SndStream::Paused;
		}
		for (int i = 0; i < 20; i++) {
			SND_VOICEID voice = sndFXCheck(groups[i].voice);
			if (voice != SND_ID_ERROR)
				sndFXVolume(voice, 0);
		}
		sndVolume(0, 0, 255);
	}
}

void MusyxMgr::restart()
{
#ifdef TARGET_PC
	if (!paused)
		return;
	AudioLock lock;
#endif
	if (paused) {
		sys->getLog(0)->printf("Snd restart\n");
		paused = false;
		for (int i = 0; i < 3; i++) {
			if (streams[i].state == SndStream::Paused)
				streams[i].state = SndStream::Playing;
		}
		for (int i = 0; i < 20; i++) {
			if (sndFXCheck(groups[i].voice) != SND_ID_ERROR)
#ifdef TARGET_PC
				sndFXVolume(groups[i].voice, groups[i].volume);
#else
				sndFXVolume(groups[i].volume, 0);
#endif
		}
		sndVolume(127, 0, 255);
	}
}

static inline void setVolPan(float distance, float dot, int* volume, int* pan)
{
	*volume = 127.0f * (float)(1.0 - distance / maxDistance);
	*pan = (int)(63.0f * dot) + 63;
}

static inline bool calcVolPan(Object* object, int* volume, int* pan, Vector3& delta, Vector3& right)
{
	if (object) {
		Vector3& pos = object->pos;
		float distance = PSVECDistance(&pos, &doshCam->pos);
		if (distance < maxDistance) {
			float* row = doshCam->view.m[0];
			right.x = row[0];
			right.y = row[1];
			right.z = row[2];
			delta = object->pos;
			delta -= doshCam->pos;
			delta.normalize();
			float dot = delta.dot(right);
			setVolPan(distance, dot, volume, pan);
			return true;
		}
	}
	return false;
}

void MusyxMgr::playGroup(int group, Object* object)
{
	if (!paused) {
		int volume;
		int pan;
		char padding[8];
		Vector3 delta;
		Vector3 right;
		if (calcVolPan(object, &volume, &pan, delta, right)) {
			groups[group].fading = true;
			groups[group].targetVolume = volume;
			groups[group].pan = pan;
		}
	}
}

void MusyxMgr::playStereoGroup(int group, float gain)
{
	char padding[8];
	if (!paused) {
		playGroupImmediately(groups[group], gain, 0);
	}
	if (!paused) {
		playGroupImmediately(groups[group + 1], gain, 126);
	}
}

bool MusyxMgr::getVolPan(Object* object, int* volume, int* pan)
{
	char paddingHigh[12];
	Vector3 right;
	Vector3 delta;
	char paddingLow[12];
	if (object) {
		float distance = PSVECDistance(&object->pos, &doshCam->pos);
		if (distance < maxDistance) {
			float* row = doshCam->view.m[0];
			right.x = row[0];
			right.y = row[1];
			right.z = row[2];
			delta = object->pos;
			delta -= doshCam->pos;
			delta.normalize();
			float dot = PSVECDotProduct(&delta, &right);
			setVolPan(distance, dot, volume, pan);
			return true;
		}
	}
	return false;
}

void MusyxMgr::loopFX(int id, Object* object)
{
	if (sndFXCheck(effects[id]) == SND_ID_ERROR) {
		if (object) {
			int pan;
			int volume;
			if (getVolPan(object, &volume, &pan))
				effects[id] = sndFXStartEx(id, volume, pan, 0);
		} else {
			effects[id] = sndFXStartEx(id, 127, 64, 0);
		}
	}
	if (object) {
		SND_VOICEID voice = sndFXCheck(effects[id]);
		if (voice != SND_ID_ERROR) {
			int volume;
			int pan;
			char padding[8];
			Vector3 delta;
			Vector3 right;
			if (calcVolPan(object, &volume, &pan, delta, right)) {
				sndFXVolume(voice, volume);
				sndFXPanning(voice, pan);
			} else {
				sndFXVolume(voice, 0);
			}
		}
	}
}

void MusyxMgr::playFX(int id, bool force, Object* object)
{
	char padding[12];
	Vector3 delta;
	Vector3 right;
	if (sndFXCheck(effects[id]) == SND_ID_ERROR || force) {
		if (object) {
			int volume;
			int pan;
			if (calcVolPan(object, &volume, &pan, delta, right))
				effects[id] = sndFXStartEx(id, volume, pan, 0);
		} else {
			effects[id] = sndFXStartEx(id, 127, 64, 0);
		}
	}
}

void MusyxMgr::stopFX(int id)
{
	SND_VOICEID voice = sndFXCheck(effects[id]);
	if (voice != SND_ID_ERROR) {
		sndFXKeyOff(voice);
		effects[id] = SND_ID_ERROR;
	}
}
