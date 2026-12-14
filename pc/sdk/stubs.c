#include "pc_gx.h"
#include <charPipeline/SKNControl.h>
#include <dolphin/hio.h>
#include <dolphin/os.h>
#include <dolphin/vi.h>
#include <stdio.h>

#define STUB() do { static bool logged; if (!logged) { logged = true; fprintf(stderr, "[stub] %s\n", __func__); } } while (0)

void GXPeekARGB(u16 x, u16 y, u32* color) { STUB(); *color = 0; }
void GXPokeARGB(u16 x, u16 y, u32 color) { STUB(); }
void GXPokeAlphaUpdate(GXBool enable) { STUB(); }
void GXPokeBlendMode(GXBlendMode mode, GXBlendFactor src, GXBlendFactor dst, GXLogicOp op) { STUB(); }
void GXPokeZMode(GXBool compare, GXCompare func, GXBool update) { STUB(); }
void GXReadXfRasMetric(u32* in, u32* out, u32* busy, u32* clocks) { STUB(); *in = *out = *busy = *clocks = 0; }
GXDrawSyncCallback GXSetDrawSyncCallback(GXDrawSyncCallback callback)
{
	static GXDrawSyncCallback current;
	GXDrawSyncCallback previous = current;
	current = callback;
	STUB();
	return previous;
}
void GXWaitDrawDone(void) { GXDrawDone(); }
void GXAbortFrame(void) { STUB(); }

void SKNInit(void) { STUB(); }
void SKNIt(struct Bone** bones, SKNFile* file) { STUB(); }
BOOL HIOWriteMailbox(u32 word) { STUB(); return FALSE; }
BOOL HIOWriteAsync(u32 addr, void* buffer, s32 size, HIOCallback callback) { STUB(); return FALSE; }
BOOL OSGetResetSwitchState(void) { STUB(); return FALSE; }
void VISetBlack(BOOL black) { STUB(); }
void VISetNextFrameBuffer(void* fb) { STUB(); }

u32 OSGetProgressiveMode(void) { STUB(); return 0; }
void OSSetProgressiveMode(u32 on) { STUB(); }
u32 OSGetResetCode(void) { STUB(); return 0; }
u32 VIGetDTVStatus(void) { STUB(); return 0; }
