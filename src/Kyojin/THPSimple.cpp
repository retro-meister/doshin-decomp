#include "Kyojin/THPSimple.hpp"
#ifdef TARGET_PC
#include "audio.h"
#include <atomic>
#endif
#ifdef VERSION_JP
#include "Kyojin/cubesys.hpp"
#endif
#include <dolphin/ai.h>
#include <dolphin/dvd.h>
#include <dolphin/os.h>
#ifdef TARGET_PC
namespace sdk {
#include <dolphin/thp.h>
}
using sdk::THPInit;
using sdk::THPVideoDecode;
using sdk::THPAudioDecode;
#else
#include <dolphin/thp.h>
#endif
#include <string.h>
#ifdef TARGET_PC
#include "byte_order.hpp"
#endif

#define ALIGN32(value) (((value) + 31) & ~31)

struct THPHeader {
	char magic[4];
	u32 version;
	u32 bufferSize;
	u32 audioMaxSamples;
	f32 frameRate;
	u32 numFrames;
	u32 firstFrameSize;
	u32 movieDataSize;
	u32 componentInfoOffset;
	u32 offsetsDataOffset;
	u32 movieDataOffset;
	u32 finalFrameOffset;
};

struct THPFrameComponents {
	u32 count;
	u8 types[16];
};

struct THPAudioInfo {
	u32 channels;
	u32 frequency;
	u32 samples;
#ifdef VERSION_PAL
	u32 tracks;
#endif
};

struct THPReadBuffer {
	s32* data;
	s32 frame;
	BOOL full;
};

struct THPTexture {
	u8* y;
	u8* u;
	u8* v;
	s32 frame;
};

struct THPAudioBuffer {
	s16* data;
	s16* current;
	u32 samples;
};

struct THPSimpleControl {
	DVDFileInfo file;
	THPHeader header;
	THPFrameComponents components;
	THPVideoInfo video;
	THPAudioInfo audio;
	void* work;
	BOOL open;
	u8 loading;
	u8 playing;
	u8 loop;
	u8 hasAudio;
	s32 readOffset;
	BOOL dvdError;
	u32 dvdReading;
	s32 decodeIndex;
	s32 writeIndex;
	s32 readSize;
	u32 frameNumber;
#ifdef VERSION_PAL
	f32 volume;
	f32 targetVolume;
	f32 volumeStep;
	s32 volumeFrames;
#endif
	THPReadBuffer readBuffers[10];
	THPTexture texture;
	THPAudioBuffer audioBuffers[3];
	s32 audioWriteIndex;
	s32 audioReadIndex;
};

static BOOL Initialized;
#ifdef VERSION_PAL
static s32 SoundBufferIndex;
static AIDCallback OldAIDCallback;
static s16* LastAudioBuffer;
static s16* CurAudioBuffer;
static s32 AudioSystem;
#endif

static THPSimpleControl SimpleControl;
#ifdef TARGET_PC
alignas(32) static u8 WorkBuffer[64];
#else
static u8 WorkBuffer[64] ATTRIBUTE_ALIGN(32);
#endif
#ifdef VERSION_PAL
static s16 SoundBuffer[2][320];
#endif

static void __THPSimpleDVDCallback(s32 result, DVDFileInfo* fileInfo);
static void ReadFrameAsync();
static inline BOOL VideoDecode(void* data);
#ifdef VERSION_PAL
static void THPAudioMixCallback();

BOOL THPSimpleInit(s32 audioSystem)
{
	BOOL interrupts;

	memset(&SimpleControl, 0, sizeof(SimpleControl));
	LCEnable();
	if (THPInit() == 0) {
		return 0;
	}
	interrupts = OSDisableInterrupts();
	AudioSystem = audioSystem;
	SoundBufferIndex = 0;
	LastAudioBuffer = 0;
	CurAudioBuffer = 0;
	OldAIDCallback = AIRegisterDMACallback(THPAudioMixCallback);
	if (OldAIDCallback == 0 && AudioSystem != 0) {
		AIRegisterDMACallback(0);
		OSRestoreInterrupts(interrupts);
		return 0;
	}
	OSRestoreInterrupts(interrupts);
	if (AudioSystem == 0) {
		memset(SoundBuffer, 0, sizeof(SoundBuffer));
		DCFlushRange(SoundBuffer, sizeof(SoundBuffer));
#ifdef TARGET_PC
		AIInitDMA((uintptr_t) &SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
#else
		AIInitDMA((u32) &SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
#endif
#ifndef TARGET_PC
		AIStartDMA();
#endif
	}
	Initialized = 1;
	return 1;
}
#else
BOOL THPSimpleInit(void)
{
	memset(&SimpleControl, 0, sizeof(SimpleControl));
	LCEnable();
	if (THPInit()) {
		Initialized = 1;
		return 1;
	}
	return 0;
}
#endif

void THPSimpleQuit(void)
{
	LCDisable();
#ifdef VERSION_PAL
	BOOL interrupts = OSDisableInterrupts();
#ifdef TARGET_PC
	AIRegisterDMACallback(OldAIDCallback);
#else
	if (OldAIDCallback) {
		AIRegisterDMACallback(OldAIDCallback);
	}
#endif
	OSRestoreInterrupts(interrupts);
#endif
	Initialized = 0;
}

#ifdef VERSION_JP
static void readCallback(s32 result, DVDFileInfo* fileInfo)
{
}
#endif

static inline s32 ReadMovieInfo(s32 size, s32 offset)
{
#ifdef VERSION_PAL
	return DVDReadPrio(&SimpleControl.file, WorkBuffer, size, offset, 2);
#else
	return DVDReadAsyncPrio(&SimpleControl.file, WorkBuffer, size, offset, readCallback, 2);
#endif
}

static inline void CopyMovieInfo(void* dst, u32 size)
{
#ifdef VERSION_JP
	while (DVDGetCommandBlockStatus(&SimpleControl.file.cb) != DVD_STATE_END) {
		cubeSys.checkDisk(true);
	}
#endif
	memcpy(dst, WorkBuffer, size);
#ifdef TARGET_PC
	if (dst == &SimpleControl.header) {
		disc::decodeWords(static_cast<u8*>(dst) + 4, (size - 4) / 4);
	} else if (dst == &SimpleControl.components) {
		disc::decodeWords(dst, 1);
	} else {
		disc::decodeWords(dst, size / 4);
	}
#endif
}

BOOL THPSimpleOpen(char* path)
{
	s32 offset;
	s32 i;

	if (Initialized == 0) {
		return 0;
	}
	if (SimpleControl.open != 0) {
		return 0;
	}
	memset(&SimpleControl.video, 0, sizeof(SimpleControl.video));
	memset(&SimpleControl.audio, 0, sizeof(SimpleControl.audio));
	if (DVDOpen(path, &SimpleControl.file) == 0) {
		return 0;
	}
	if (ReadMovieInfo(0x40, 0) < 0) {
		DVDClose(&SimpleControl.file);
		return 0;
	}
	CopyMovieInfo(&SimpleControl.header, sizeof(SimpleControl.header));
	if (strcmp(SimpleControl.header.magic, "THP") != 0) {
		DVDClose(&SimpleControl.file);
		return 0;
	}
#ifdef VERSION_PAL
	if (SimpleControl.header.version != 0x11000) {
#else
	if (SimpleControl.header.version != 0x10000) {
#endif
		DVDClose(&SimpleControl.file);
		return 0;
	}
	offset = SimpleControl.header.componentInfoOffset;
	if (ReadMovieInfo(0x20, offset) < 0) {
		DVDClose(&SimpleControl.file);
		return 0;
	}
	CopyMovieInfo(&SimpleControl.components, sizeof(SimpleControl.components));
	offset += sizeof(SimpleControl.components);
	SimpleControl.hasAudio = 0;
	for (i = 0; i < SimpleControl.components.count; i++) {
		switch (SimpleControl.components.types[i]) {
			case 0:
				if (ReadMovieInfo(0x20, offset) < 0) {
					DVDClose(&SimpleControl.file);
					return 0;
				}
				CopyMovieInfo(&SimpleControl.video, sizeof(SimpleControl.video));
				offset += sizeof(SimpleControl.video);
				break;
			case 1:
				if (ReadMovieInfo(0x20, offset) < 0) {
					DVDClose(&SimpleControl.file);
					return 0;
				}
				CopyMovieInfo(&SimpleControl.audio, sizeof(SimpleControl.audio));
				SimpleControl.hasAudio = 1;
				offset += sizeof(SimpleControl.audio);
				break;
			default:
				return 0;
		}
	}
	SimpleControl.readOffset = SimpleControl.header.movieDataOffset;
	SimpleControl.readSize = SimpleControl.header.firstFrameSize;
	SimpleControl.writeIndex = 0;
	SimpleControl.frameNumber = 0;
	SimpleControl.dvdError = 0;
	SimpleControl.texture.frame = -1;
	SimpleControl.decodeIndex = 0;
	SimpleControl.audioWriteIndex = 0;
	SimpleControl.audioReadIndex = 0;
	SimpleControl.loading = 0;
	SimpleControl.playing = 0;
	SimpleControl.loop = 0;
	SimpleControl.open = 1;
#ifdef VERSION_PAL
	SimpleControl.volume = 127.0f;
	SimpleControl.targetVolume = SimpleControl.volume;
	SimpleControl.volumeFrames = 0;
#endif
	return 1;
}

BOOL THPSimpleClose(void)
{
	if (SimpleControl.open != 0 && SimpleControl.loading == 0) {
		if (SimpleControl.hasAudio != 0) {
			if (SimpleControl.playing == 1) {
				return 0;
			}
		} else {
			SimpleControl.playing = 0;
		}
		if (SimpleControl.dvdReading == 0) {
			SimpleControl.open = 0;
			DVDClose(&SimpleControl.file);
			return 1;
		}
	}
	return 0;
}

u32 THPSimpleCalcNeedMemory(void)
{
	s32 size;

	if (SimpleControl.open != 0) {
		size = ALIGN32(SimpleControl.header.bufferSize) * 10;
		size += ALIGN32(SimpleControl.video.width * SimpleControl.video.height);
		size += ALIGN32(SimpleControl.video.width * SimpleControl.video.height / 4);
		size += ALIGN32(SimpleControl.video.width * SimpleControl.video.height / 4);
		if (SimpleControl.hasAudio != 0) {
			size += ALIGN32(SimpleControl.header.audioMaxSamples * 4) * 3;
		}
		size += 0x1000;
		return size;
	}
	return 0;
}

BOOL THPSimpleSetBuffer(void* buffer)
{
	u8* next;
	u32 ySize;
	u32 uvSize;
	u32 i;

	if (SimpleControl.open != 0 && SimpleControl.loading == 0) {
		if (SimpleControl.playing == 1) {
			return 0;
		}
		ySize = ALIGN32(SimpleControl.video.width * SimpleControl.video.height);
		uvSize = ALIGN32(SimpleControl.video.width * SimpleControl.video.height / 4);
		next = (u8*) buffer;
		SimpleControl.texture.y = (u8*) buffer;
		DCInvalidateRange(next, ySize);
		next += ySize;
		SimpleControl.texture.u = next;
		DCInvalidateRange(next, uvSize);
		next += uvSize;
		SimpleControl.texture.v = next;
		DCInvalidateRange(next, uvSize);
		next += uvSize;
		for (i = 0; i < 10; i++) {
			SimpleControl.readBuffers[i].data = (s32*) next;
			next += ALIGN32(SimpleControl.header.bufferSize);
			SimpleControl.readBuffers[i].full = 0;
		}
		if (SimpleControl.hasAudio != 0) {
			for (i = 0; i < 3; i++) {
				SimpleControl.audioBuffers[i].data = (s16*) next;
				SimpleControl.audioBuffers[i].current = (s16*) next;
				SimpleControl.audioBuffers[i].samples = 0;
				next += ALIGN32(SimpleControl.header.audioMaxSamples * 4);
			}
		}
		SimpleControl.work = next;
	}
	return 1;
}

#ifdef VERSION_PAL
#include "THPReadFrame.inc"
#endif

#ifdef TARGET_PC
static std::atomic<s32> movieReadResult;

static void __THPSimpleDVDCallback(s32 result, DVDFileInfo*)
{
	movieReadResult = result;
}

static void finishMovieRead(s32 result)
#else
static void __THPSimpleDVDCallback(s32 result, DVDFileInfo* fileInfo)
#endif
{
	if (result == -1) {
		SimpleControl.dvdError = 1;
		return;
	}
	if (result != -3) {
		SimpleControl.dvdReading = 0;
#ifdef TARGET_PC
		disc::decodeWords(SimpleControl.readBuffers[SimpleControl.writeIndex].data, SimpleControl.components.count + 2);
#endif
		SimpleControl.readBuffers[SimpleControl.writeIndex].frame = SimpleControl.frameNumber;
		SimpleControl.frameNumber++;
		SimpleControl.readBuffers[SimpleControl.writeIndex].full = 1;
		SimpleControl.readOffset += SimpleControl.readSize;
		SimpleControl.readSize = *SimpleControl.readBuffers[SimpleControl.writeIndex].data;
		SimpleControl.writeIndex = SimpleControl.writeIndex + 1 >= 10 ? 0 : SimpleControl.writeIndex + 1;
		if (SimpleControl.readBuffers[SimpleControl.writeIndex].full == 0 && SimpleControl.dvdError == 0 && SimpleControl.loading == 1) {
			if (SimpleControl.frameNumber > SimpleControl.header.numFrames - 1) {
				if (SimpleControl.loop != 1) {
					return;
				}
				SimpleControl.frameNumber = 0;
				SimpleControl.readOffset = SimpleControl.header.movieDataOffset;
				SimpleControl.readSize = SimpleControl.header.firstFrameSize;
			}
			SimpleControl.dvdReading = 1;
			if (DVDReadAsyncPrio(&SimpleControl.file, SimpleControl.readBuffers[SimpleControl.writeIndex].data, SimpleControl.readSize, SimpleControl.readOffset, __THPSimpleDVDCallback, 2) != 1) {
				SimpleControl.dvdReading = 0;
				SimpleControl.dvdError = 1;
			}
		}
	}
}

BOOL THPSimplePreLoad(BOOL loop)
{
	s32 i;
	u32 count;
	s32 nextIndex;

	if (SimpleControl.open != 0 && SimpleControl.loading == 0) {
#ifdef TARGET_PC
		movieReadResult = 0;
#endif
		count = 10;
		if (loop == 0 && SimpleControl.header.numFrames < 10) {
			count = SimpleControl.header.numFrames;
		}
		for (i = 0; i < count; i++) {
			if (DVDReadPrio(&SimpleControl.file, SimpleControl.readBuffers[SimpleControl.writeIndex].data, SimpleControl.readSize, SimpleControl.readOffset, 2) < 0) {
				SimpleControl.dvdError = 1;
				return 0;
			}
#ifdef TARGET_PC
			disc::decodeWords(SimpleControl.readBuffers[SimpleControl.writeIndex].data, SimpleControl.components.count + 2);
#endif
			SimpleControl.readOffset += SimpleControl.readSize;
			SimpleControl.readSize = *SimpleControl.readBuffers[SimpleControl.writeIndex].data;
			SimpleControl.readBuffers[SimpleControl.writeIndex].full = 1;
			SimpleControl.readBuffers[SimpleControl.writeIndex].frame = SimpleControl.frameNumber;
			if (SimpleControl.writeIndex + 1 >= 10) {
				nextIndex = 0;
			} else {
				nextIndex = SimpleControl.writeIndex + 1;
			}
			SimpleControl.writeIndex = nextIndex;
			SimpleControl.frameNumber++;
			if (SimpleControl.frameNumber > SimpleControl.header.numFrames - 1 && SimpleControl.loop == 1) {
				SimpleControl.frameNumber = 0;
				SimpleControl.readOffset = SimpleControl.header.movieDataOffset;
				SimpleControl.readSize = SimpleControl.header.firstFrameSize;
			}
		}
		SimpleControl.loop = loop;
		SimpleControl.loading = 1;
		return 1;
	}
	return 0;
}

void THPSimpleAudioStart(void)
{
	SimpleControl.playing = 1;
#ifdef TARGET_PC
	AIStartDMA();
#endif
}

void THPSimpleAudioStop(void)
{
#ifdef TARGET_PC
	AIStopDMA();
#endif
	SimpleControl.playing = 0;
}

BOOL THPSimpleLoadStop(void)
{
	s32 i;

	if (SimpleControl.open != 0 && SimpleControl.playing == 0) {
		SimpleControl.loading = 0;
		if (SimpleControl.dvdReading != 0) {
			DVDCancel(&SimpleControl.file.cb);
			SimpleControl.dvdReading = 0;
		}
		for (i = 0; i < 10; i++) {
			SimpleControl.readBuffers[i].full = 0;
		}
		for (i = 0; i < 3; i++) {
			SimpleControl.audioBuffers[i].samples = 0;
		}
		SimpleControl.texture.frame = -1;
		SimpleControl.readOffset = SimpleControl.header.movieDataOffset;
		SimpleControl.readSize = SimpleControl.header.firstFrameSize;
		SimpleControl.writeIndex = 0;
		SimpleControl.frameNumber = 0;
		SimpleControl.dvdError = 0;
		SimpleControl.decodeIndex = 0;
		SimpleControl.audioWriteIndex = 0;
		SimpleControl.audioReadIndex = 0;
#ifdef VERSION_PAL
		SimpleControl.volume = SimpleControl.targetVolume;
		SimpleControl.volumeFrames = 0;
#endif
		return 1;
	}
	return 0;
}

#ifdef VERSION_JP
#include "THPReadFrame.inc"
#endif

#ifdef VERSION_PAL
s32 THPSimpleDecode(s32 audioTrack)
#else
s32 THPSimpleDecode(void)
#endif
{
	s32 i;
	u8* data;
	s32* sizes;
	s32 audioInterrupts;
	s32 samples;
	s32 readInterrupts;

#ifdef TARGET_PC
	if (s32 result = movieReadResult.exchange(0))
		finishMovieRead(result);
	if (SimpleControl.dvdError)
		return 1;
#endif
	if (SimpleControl.readBuffers[SimpleControl.decodeIndex].full != 0) {
		sizes = SimpleControl.readBuffers[SimpleControl.decodeIndex].data + 2;
		data = (u8*) (&SimpleControl.readBuffers[SimpleControl.decodeIndex].data[SimpleControl.components.count] + 2);
		if (SimpleControl.hasAudio != 0) {
#ifdef VERSION_PAL
			if (audioTrack < 0 || audioTrack >= SimpleControl.audio.tracks) {
				return 4;
			}
#else
			const s32 audioTrack = 0;
#endif
#ifdef TARGET_PC
			pcAudioLock();
			bool available = SimpleControl.audioBuffers[SimpleControl.audioWriteIndex].samples == 0;
			pcAudioUnlock();
			if (available) {
#else
			if (SimpleControl.audioBuffers[SimpleControl.audioWriteIndex].samples == 0) {
#endif
				for (i = 0; i < SimpleControl.components.count; data += *sizes, sizes++, i++) {
					switch (SimpleControl.components.types[i]) {
						case 0:
							if (VideoDecode(data) == 0) {
								return 1;
							}
							break;
						case 1:
							samples = THPAudioDecode(SimpleControl.audioBuffers[SimpleControl.audioWriteIndex].data, data + *sizes * audioTrack, 0);
#ifdef TARGET_PC
							pcAudioLock();
#endif
							audioInterrupts = OSDisableInterrupts();
							SimpleControl.audioBuffers[SimpleControl.audioWriteIndex].samples = samples;
							SimpleControl.audioBuffers[SimpleControl.audioWriteIndex].current = SimpleControl.audioBuffers[SimpleControl.audioWriteIndex].data;
							OSRestoreInterrupts(audioInterrupts);
#ifdef TARGET_PC
							pcAudioUnlock();
#endif
							SimpleControl.audioWriteIndex++;
							if (SimpleControl.audioWriteIndex >= 3) {
								SimpleControl.audioWriteIndex = 0;
							}
							break;
					}
				}
			} else {
				return 3;
			}
		} else {
			for (i = 0; i < SimpleControl.components.count; data += *sizes, sizes++, i++) {
				switch ((s32) SimpleControl.components.types[i]) {
					case 0:
						if (VideoDecode(data) == 0) {
							return 1;
						}
						break;
				}
			}
		}
		SimpleControl.readBuffers[SimpleControl.decodeIndex].full = 0;
		SimpleControl.decodeIndex = SimpleControl.decodeIndex + 1 >= 10 ? 0 : SimpleControl.decodeIndex + 1;
		readInterrupts = OSDisableInterrupts();
		if (SimpleControl.readBuffers[SimpleControl.writeIndex].full == 0 && SimpleControl.dvdReading == 0) {
			ReadFrameAsync();
		}
		OSRestoreInterrupts(readInterrupts);
		return 0;
	} else {
		return 2;
	}
}

static inline BOOL VideoDecode(void* data)
{
	if (THPVideoDecode(data, SimpleControl.texture.y, SimpleControl.texture.u, SimpleControl.texture.v, SimpleControl.work) == 0) {
		SimpleControl.texture.frame = SimpleControl.readBuffers[SimpleControl.decodeIndex].frame;
		return 1;
	}
	return 0;
}

s32 THPSimpleDrawCurrentFrame(GXRenderModeObj* mode, s32 x, s32 y, s32 width, s32 height)
{
	if (SimpleControl.texture.frame >= 0) {
		THPGXYuv2RgbSetup(mode);
		THPGXYuv2RgbDraw(SimpleControl.texture.y, SimpleControl.texture.u, SimpleControl.texture.v, x, y, SimpleControl.video.width, SimpleControl.video.height, width, height);
		THPGXRestore();
		return SimpleControl.texture.frame;
	}
	return -1;
}

static u16 VolumeTable[] = {
	0x0000, 0x0002, 0x0008, 0x0012, 0x0020, 0x0032, 0x0049, 0x0063,
	0x0082, 0x00A4, 0x00CB, 0x00F5, 0x0124, 0x0157, 0x018E, 0x01C9,
	0x0208, 0x024B, 0x0292, 0x02DD, 0x032C, 0x037F, 0x03D7, 0x0432,
	0x0492, 0x04F5, 0x055D, 0x05C9, 0x0638, 0x06AC, 0x0724, 0x07A0,
	0x0820, 0x08A4, 0x092C, 0x09B8, 0x0A48, 0x0ADD, 0x0B75, 0x0C12,
	0x0CB2, 0x0D57, 0x0DFF, 0x0EAC, 0x0F5D, 0x1012, 0x10CA, 0x1187,
	0x1248, 0x130D, 0x13D7, 0x14A4, 0x1575, 0x164A, 0x1724, 0x1801,
	0x18E3, 0x19C8, 0x1AB2, 0x1BA0, 0x1C91, 0x1D87, 0x1E81, 0x1F7F,
	0x2081, 0x2187, 0x2291, 0x239F, 0x24B2, 0x25C8, 0x26E2, 0x2801,
	0x2923, 0x2A4A, 0x2B75, 0x2CA3, 0x2DD6, 0x2F0D, 0x3048, 0x3187,
	0x32CA, 0x3411, 0x355C, 0x36AB, 0x37FF, 0x3956, 0x3AB1, 0x3C11,
	0x3D74, 0x3EDC, 0x4048, 0x41B7, 0x432B, 0x44A3, 0x461F, 0x479F,
	0x4923, 0x4AAB, 0x4C37, 0x4DC7, 0x4F5C, 0x50F4, 0x5290, 0x5431,
	0x55D6, 0x577E, 0x592B, 0x5ADC, 0x5C90, 0x5E49, 0x6006, 0x61C7,
	0x638C, 0x6555, 0x6722, 0x68F4, 0x6AC9, 0x6CA2, 0x6E80, 0x7061,
	0x7247, 0x7430, 0x761E, 0x7810, 0x7A06, 0x7C00, 0x7DFE, 0x8000
};

static inline void AdvanceAudioBuffer(s16* movieSample, u32 count)
{
	SimpleControl.audioBuffers[SimpleControl.audioReadIndex].samples -= count;
	SimpleControl.audioBuffers[SimpleControl.audioReadIndex].current = movieSample;
	if (SimpleControl.audioBuffers[SimpleControl.audioReadIndex].samples == 0) {
		SimpleControl.audioReadIndex++;
		if (SimpleControl.audioReadIndex >= 3) {
			SimpleControl.audioReadIndex = 0;
		}
	}
}

#ifdef VERSION_PAL
static void MixAudio(s16* output, s16* input, u32 frames)
{
	s32 sample;
	u32 count;
	u32 remaining;
	s32 i;
	u16 volume;
	s16* inputSample;
	s16* outputSample;
	s16* movieSample;

	if (input) {
		if (SimpleControl.open != 0 && SimpleControl.playing == 1 && SimpleControl.hasAudio != 0) {
			remaining = frames;
			outputSample = output;
			inputSample = input;
			while (1) {
				if (SimpleControl.audioBuffers[SimpleControl.audioReadIndex].samples == 0) {
					break;
				}
				if (SimpleControl.audioBuffers[SimpleControl.audioReadIndex].samples >= remaining) {
					count = remaining;
				} else {
					count = SimpleControl.audioBuffers[SimpleControl.audioReadIndex].samples;
				}
				movieSample = SimpleControl.audioBuffers[SimpleControl.audioReadIndex].current;
				for (i = 0; i < count; i++) {
					if (SimpleControl.volumeFrames != 0) {
						SimpleControl.volumeFrames--;
						SimpleControl.volume += SimpleControl.volumeStep;
					} else {
						SimpleControl.volume = SimpleControl.targetVolume;
					}
					volume = VolumeTable[(s32) SimpleControl.volume];
					sample = *inputSample + ((volume * *movieSample) >> 0xF);
					if (sample < -0x8000) {
						sample = -0x8000;
					}
					if (sample > 0x7FFF) {
						sample = 0x7FFF;
					}
					*outputSample = sample;
					outputSample++;
					inputSample++;
					movieSample++;
					sample = *inputSample + ((volume * *movieSample) >> 0xF);
					if (sample < -0x8000) {
						sample = -0x8000;
					}
					if (sample > 0x7FFF) {
						sample = 0x7FFF;
					}
					*outputSample = sample;
					outputSample++;
					inputSample++;
					movieSample++;
				}
				remaining -= count;
				AdvanceAudioBuffer(movieSample, count);
				if (remaining == 0) {
					goto done;
				}
			}
			memcpy(outputSample, inputSample, remaining * 4);
		} else {
			memcpy(output, input, frames * 4);
		}
	} else if (SimpleControl.open != 0 && SimpleControl.playing == 1 && SimpleControl.hasAudio != 0) {
		remaining = frames;
		outputSample = output;
		while (1) {
			if (SimpleControl.audioBuffers[SimpleControl.audioReadIndex].samples == 0) {
				break;
			}
			if (SimpleControl.audioBuffers[SimpleControl.audioReadIndex].samples >= remaining) {
				count = remaining;
			} else {
				count = SimpleControl.audioBuffers[SimpleControl.audioReadIndex].samples;
			}
			movieSample = SimpleControl.audioBuffers[SimpleControl.audioReadIndex].current;
			for (i = 0; i < count; i++) {
				if (SimpleControl.volumeFrames != 0) {
					SimpleControl.volumeFrames--;
					SimpleControl.volume += SimpleControl.volumeStep;
				} else {
					SimpleControl.volume = SimpleControl.targetVolume;
				}
				volume = VolumeTable[(s32) SimpleControl.volume];
				sample = (volume * *movieSample) >> 0xF;
				if (sample < -0x8000) {
					sample = -0x8000;
				}
				if (sample > 0x7FFF) {
					sample = 0x7FFF;
				}
				*outputSample = sample;
				outputSample++;
				movieSample++;
				sample = (volume * *movieSample) >> 0xF;
				if (sample < -0x8000) {
					sample = -0x8000;
				}
				if (sample > 0x7FFF) {
					sample = 0x7FFF;
				}
				*outputSample = sample;
				outputSample++;
				movieSample++;
			}
			remaining -= count;
			AdvanceAudioBuffer(movieSample, count);
			if (remaining == 0) {
				goto done;
			}
		}
		memset(outputSample, 0, remaining * 4);
	} else {
		memset(output, 0, frames * 4);
	}
done:
	return;
}
#else
u32 THPSimpleAudioOutput(s16* output, u32 frames, s32 volume)
{
	if (volume < 0) {
		volume = 0;
	}
	if (volume > 127) {
		volume = 127;
	}
	u32 total;
	u16 gain = VolumeTable[volume];
	if (SimpleControl.open != 0 && SimpleControl.playing == 1 && SimpleControl.hasAudio != 0) {
		total = 0;
		do {
			u32 count;
			u32 available = SimpleControl.audioBuffers[SimpleControl.audioReadIndex].samples;
			if (!available) {
				break;
			}
			if (available >= frames) {
				count = frames;
			} else {
				count = available;
			}
			s16* movieSample = SimpleControl.audioBuffers[SimpleControl.audioReadIndex].current;
			for (u32 i = 0; i < count * 2; i++) {
				s32 sample = *output + ((gain * *movieSample) >> 15);
				if (sample < -0x7FFF) {
					sample = -0x7FFF;
				}
				if (sample > 0x8000) {
					sample = 0x8000;
				}
				*output++ = (s16)sample;
				movieSample++;
			}
			total += count;
			frames -= count;
			AdvanceAudioBuffer(movieSample, count);
		} while (frames);
		return total;
	}
	return 0;
}
#endif

BOOL THPSimpleGetVideoInfo(THPVideoInfo* info)
{
	if (SimpleControl.open != 0) {
		memcpy(info, &SimpleControl.video, sizeof(*info));
		return 1;
	}
	return 0;
}

u32 THPSimpleGetTotalFrame(void)
{
	if (SimpleControl.open != 0) {
		return SimpleControl.header.numFrames;
	}
	return 0;
}

#ifdef VERSION_PAL
static void THPAudioMixCallback(void)
{
	BOOL interrupts;

	if (AudioSystem == 0) {
		SoundBufferIndex ^= 1;
#ifdef TARGET_PC
		AIInitDMA((uintptr_t) SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
#else
		AIInitDMA((u32) SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
#endif
		interrupts = OSEnableInterrupts();
		MixAudio(SoundBuffer[SoundBufferIndex], 0, 0xA0);
		DCFlushRange(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
		OSRestoreInterrupts(interrupts);
	} else {
		if (AudioSystem == 1) {
			if (LastAudioBuffer) {
				CurAudioBuffer = LastAudioBuffer;
			}
			OldAIDCallback();
#ifdef TARGET_PC
			LastAudioBuffer = pcAudioDmaBuffer();
#else
			LastAudioBuffer = (s16*) (AIGetDMAStartAddr() + 0x80000000);
#endif
		} else {
			OldAIDCallback();
#ifdef TARGET_PC
			CurAudioBuffer = pcAudioDmaBuffer();
#else
			CurAudioBuffer = (s16*) (AIGetDMAStartAddr() + 0x80000000);
#endif
		}
		SoundBufferIndex ^= 1;
#ifdef TARGET_PC
		AIInitDMA((uintptr_t) SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
#else
		AIInitDMA((u32) SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
#endif
		interrupts = OSEnableInterrupts();
		if (CurAudioBuffer) {
			DCInvalidateRange(CurAudioBuffer, sizeof(SoundBuffer[0]));
		}
		MixAudio(SoundBuffer[SoundBufferIndex], CurAudioBuffer, 0xA0);
		DCFlushRange(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
		OSRestoreInterrupts(interrupts);
	}
}
#endif
