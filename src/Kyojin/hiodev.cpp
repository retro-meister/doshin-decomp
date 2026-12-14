#include <dolphin.h>
#include <string.h>
#include "Kyojin/hiodev.hpp"

extern "C" {
#include <dolphin/hio.h>
}

#define HIO_BUFFER_SIZE 0x8000

#define HIO_FLUSH()                                                                            \
	{                                                                                          \
		while (!Ready || Busy) {                                                               \
		}                                                                                      \
		BOOL enabled = OSDisableInterrupts();                                                  \
		if (Current < Pointer) {                                                               \
			Busy = TRUE;                                                                       \
			Ready = FALSE;                                                                     \
			OSRestoreInterrupts(enabled);                                                      \
			DCStoreRange(Current, HIO_BUFFER_SIZE);                                            \
			currLen = Pointer - Current;                                                       \
			HIOWriteAsync(0x4000, Current, HIO_BUFFER_SIZE, TxCallback);                       \
			Pointer = Current = (Current == Buffer) ? Buffer + HIO_BUFFER_SIZE : Buffer;       \
		}                                                                                      \
		OSRestoreInterrupts(enabled);                                                          \
	}

#ifdef TARGET_PC
alignas(32) static u8 Buffer[HIO_BUFFER_SIZE * 2];
alignas(32) static u8 inBuffer[HIO_BUFFER_SIZE];
#else
static u8 Buffer[HIO_BUFFER_SIZE * 2] ATTRIBUTE_ALIGN(32);
static u8 inBuffer[HIO_BUFFER_SIZE] ATTRIBUTE_ALIGN(32);
#endif
static u8* Current = Buffer;
static u8* Pointer = Buffer;
static volatile BOOL Ready = TRUE;
static volatile BOOL Busy;
static int currPort;
static u32 currLen;

static void TxCallback()
{
	HIOWriteMailbox((currPort << 16) | currLen);
	Busy = FALSE;
}

void HIODevice::flush()
{
	HIO_FLUSH();
}

int HIODevice::write(int port, void* data, int size)
{
	if (currPort != port) {
		HIO_FLUSH();
	}
	currPort = port;
	u8* src = (u8*)data;
	while (size > 0) {
		int used = Pointer - Current;
		u32 len = (size + used < HIO_BUFFER_SIZE) ? size : HIO_BUFFER_SIZE - used;
		memcpy(Pointer, src, len);
		src += len;
		size -= len;
		Pointer += len;
		if (Current + HIO_BUFFER_SIZE <= Pointer) {
			HIO_FLUSH();
		}
	}
	return size;
}

int HIODevice::read(int port, void* data, int size)
{
	memcpy(data, inBuffer, size);
	return size;
}
