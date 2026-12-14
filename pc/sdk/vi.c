#include <aurora/aurora.h>
#include <aurora/event.h>
#include <aurora/gfx.h>
#include <dolphin/vi.h>
#include <SDL3/SDL.h>
#include <stdio.h>
#include "pc_platform.h"

static u32 retraces;
static VIRetraceCallback preRetrace;
static bool fastForward;

static void toggleFastForward(void)
{
	static char title[256];
	SDL_Window* window = aurora_get_window();
	if (!title[0] && window)
		SDL_strlcpy(title, SDL_GetWindowTitle(window), sizeof(title));
	fastForward = !fastForward;
	aurora_enable_vsync(!fastForward);
	if (window) {
		char text[300];
		SDL_snprintf(text, sizeof(text), fastForward ? "%s (fast forward)" : "%s", title);
		SDL_SetWindowTitle(window, text);
	}
}

static void handleEvent(const AuroraEvent* event)
{
	switch (event->type) {
	case AURORA_EXIT:
		doshin_quit();
		break;
	case AURORA_SDL_EVENT:
		if (event->sdl.type != SDL_EVENT_KEY_DOWN || event->sdl.key.repeat)
			break;
		if (event->sdl.key.scancode == SDL_SCANCODE_TAB)
			toggleFastForward();
		else if (event->sdl.key.key == SDLK_F1)
			doshin_state_request(1);
		else if (event->sdl.key.key == SDLK_F2)
			doshin_state_request(2);
		break;
	case AURORA_CONTROLLER_ADDED:
		fprintf(stderr, "Controller connected: %s\n", SDL_GetJoystickNameForID(event->controller));
		break;
	case AURORA_CONTROLLER_REMOVED:
		fprintf(stderr, "Controller disconnected\n");
		break;
	default:
		break;
	}
}

VIRetraceCallback VISetPreRetraceCallback(VIRetraceCallback cb)
{
	VIRetraceCallback old = preRetrace;
	preRetrace = cb;
	return old;
}

u32 VIGetRetraceCount(void) { return retraces; }
unsigned doshin_get_retraces(void) { return retraces; }
void doshin_set_retraces(unsigned count) { retraces = count; }

void VIWaitForRetrace(void)
{
	static bool active;
	static Uint64 next;
	if (active)
		aurora_end_frame();
	if (!doshin_uncapped && !fastForward) {
		Uint64 now = SDL_GetTicksNS();
		if (next > now)
			SDL_DelayPrecise(next - now);
		else if (now - next >= SDL_NS_PER_SECOND / DOSHIN_HZ)
			next = now;
		next += SDL_NS_PER_SECOND / DOSHIN_HZ;
	}
	doshin_state_frame();
	doshin_debug_frame(retraces);
	do {
		const AuroraEvent* event = aurora_update();
		for (; event && event->type != AURORA_NONE; event++)
			handleEvent(event);
		active = aurora_begin_frame();
		if (!active)
			SDL_Delay(10);
	} while (!active);
	++retraces;
	if (preRetrace)
		preRetrace(retraces);
}
