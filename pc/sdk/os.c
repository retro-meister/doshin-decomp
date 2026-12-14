#include "pc_platform.h"
#include <dolphin/os.h>
#include <SDL3/SDL.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

static u32 soundMode = 1;
#ifdef _MSC_VER
static __declspec(thread) BOOL interrupts = TRUE;
#else
static _Thread_local BOOL interrupts = TRUE;
#endif

void OSReport(const char* message, ...)
{
	va_list args;
	va_start(args, message);
	vfprintf(stderr, message, args);
	va_end(args);
}

void OSPanic(const char* file, int line, const char* message, ...)
{
	fprintf(stderr, "%s:%d ", file, line);
	va_list args;
	va_start(args, message);
	vfprintf(stderr, message, args);
	va_end(args);
	abort();
}

void OSYieldThread(void) { SDL_Delay(0); }
void OSResetSystem(int reset, u32 code, BOOL menu) { doshin_quit(); }
u8 OSGetLanguage(void) { return 5; }
u32 OSGetSoundMode(void) { return soundMode; }
void OSSetSoundMode(u32 mode) { soundMode = mode; }
BOOL OSRestoreInterrupts(BOOL level)
{
	BOOL previous = interrupts;
	interrupts = level;
	return previous;
}
BOOL OSDisableInterrupts(void) { return OSRestoreInterrupts(FALSE); }
BOOL OSEnableInterrupts(void) { return OSRestoreInterrupts(TRUE); }
