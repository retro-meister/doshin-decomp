#include "pc_gx.h"
#include <charPipeline/SKNControl.h>
#include <dolphin/hio.h>
#include <dolphin/os.h>
#include <dolphin/vi.h>
#include <stdio.h>

#define STUB() do { static bool logged; if (!logged) { logged = true; fprintf(stderr, "[stub] %s\n", __func__); } } while (0)

void GXReadXfRasMetric(u32* in, u32* out, u32* busy, u32* clocks) { STUB(); *in = *out = *busy = *clocks = 0; }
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
