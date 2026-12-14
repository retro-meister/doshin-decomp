#include <aurora/aurora.h>
#include <aurora/event.h>
#include <dolphin/vi.h>
#include <SDL3/SDL.h>
#include "pc_platform.h"

#ifdef VERSION_PAL
#define FRAME_RATE 50
#else
#define FRAME_RATE 60
#endif

static u32 retraces;
static VIRetraceCallback preRetrace;

VIRetraceCallback VISetPreRetraceCallback(VIRetraceCallback cb)
{
	VIRetraceCallback old = preRetrace;
	preRetrace = cb;
	return old;
}

u32 VIGetRetraceCount(void) { return retraces; }

void VIWaitForRetrace(void)
{
	static bool active;
	static Uint64 next;
	if (active)
		aurora_end_frame();
	Uint64 now = SDL_GetTicksNS();
	if (next > now)
		SDL_DelayPrecise(next - now);
	else if (now - next >= SDL_NS_PER_SECOND / FRAME_RATE)
		next = now;
	next += SDL_NS_PER_SECOND / FRAME_RATE;
	do {
		const AuroraEvent* event = aurora_update();
		for (; event && event->type != AURORA_NONE; event++) {
			if (event->type == AURORA_EXIT)
				doshin_quit();
		}
		active = aurora_begin_frame();
		if (!active)
			SDL_Delay(10);
	} while (!active);
	++retraces;
	if (preRetrace)
		preRetrace(retraces);
}
