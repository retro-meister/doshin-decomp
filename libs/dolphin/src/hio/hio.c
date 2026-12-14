#include <dolphin/exi.h>
#include <dolphin/hio.h>
#include <dolphin/hw_regs.h>
#include <dolphin/os.h>
#include <macros.h>
#include <stddef.h>

static s32 Chan = -1;
static u32 Dev;
static HIOCallback TxCallback;
static HIOCallback ExiCallback;
static HIOCallback RxCallback;

static void ExtHandler(s32 chan, OSContext* context)
{
	Chan = -1;
	Dev  = 0;
	if (chan < 2 && Dev == 0) {
		EXISetExiCallback(chan, NULL);
	} else if (chan == 0 && Dev == 2) {
		EXISetExiCallback(2, NULL);
	}
}

static void ExiHandler(s32 chan, OSContext* context)
{
	if (ExiCallback) {
		ExiCallback();
	}
}

static void DbgHandler(__OSInterrupt interrupt, OSContext* context)
{
	OSContext exceptionContext;

	__PIRegs[0] = 0x1000;
	if (ExiCallback) {
		OSClearContext(&exceptionContext);
		OSSetCurrentContext(&exceptionContext);
		ExiCallback();
		OSClearContext(&exceptionContext);
		OSSetCurrentContext(context);
	}
}

static void TxHandler(s32 chan, OSContext* context)
{
	EXIDeselect(Chan);
	EXIUnlock(Chan);
	if (TxCallback) {
		TxCallback();
	}
}

static void RxHandler(s32 chan, OSContext* context)
{
	EXIDeselect(Chan);
	EXIUnlock(Chan);
	if (RxCallback) {
		RxCallback();
	}
}

#ifdef VERSION_PAL
static inline BOOL CheckConsoleType(void)
{
	if (__OSGetDIConfig() == 0xFF) {
		switch (__OSDeviceCode) {
		case 0x8200:
			return TRUE;
		}
		return FALSE;
	}
	return TRUE;
}
#else
#define CheckConsoleType() (__OSGetDIConfig() != 0xFF)
#endif

BOOL HIOEnumDevices(HIOEnumCallback callback)
{
	s32 chan;
	u32 id;

	if (Chan != -1 || callback == NULL) {
		return FALSE;
	}

	Dev = 0;
	for (chan = 0; chan <= 2; chan++) {
		if (chan < 2) {
			while (EXIProbeEx(chan) == 0) {
			}
		}

		if (EXIGetID(chan, Dev, &id) != 0 && id == 0x1010000
		    && !callback(chan)) {
			return TRUE;
		}
	}

	return TRUE;
}

BOOL HIOInit(s32 chan, HIOCallback callback)
{
	int err;
	u32 cmd;
	u32 id;

	if (CheckConsoleType() == 0) {
		Chan = -1;
		Dev  = 0;
		return FALSE;
	}

	if (Chan != -1) {
		return TRUE;
	}

	Chan        = chan;
	ExiCallback = callback;
	TxCallback  = NULL;
	RxCallback  = NULL;

	if (chan < 2 && Dev == 0) {
		while (EXIProbeEx(Chan) == 0) {
		}
		if (EXIAttach(Chan, ExtHandler) == 0) {
			Chan = -1;
			Dev  = 0;
			return FALSE;
		}
	}

	if (EXILock(Chan, Dev, 0) == 0) {
		EXIDetach(Chan);
		Chan = -1;
		Dev  = 0;
		return FALSE;
	}

	if (EXISelect(Chan, Dev, 0) == 0) {
		EXIUnlock(Chan);
		EXIDetach(Chan);
		Chan = -1;
		Dev  = 0;
		return FALSE;
	}

	cmd = 0;
	err = 0;
	err |= !EXIImm(Chan, &cmd, 2, 1, 0);
	err |= !EXISync(Chan);
	err |= !EXIImm(Chan, &id, 4, 0, 0);
	err |= !EXISync(Chan);
	err |= !EXIDeselect(Chan);
	EXIUnlock(Chan);

	if (err != 0 || id != 0x1010000) {
		if (chan < 2 && Dev == 0) {
			EXIDetach(Chan);
		}
		EXIUnlock(Chan);
		Chan = -1;
		Dev  = 0;
		return FALSE;
	}

	if (ExiCallback) {
		if (chan < 2) {
			if (Dev == 0) {
				EXISetExiCallback(Chan, ExiHandler);
			} else {
				EXISetExiCallback(2, ExiHandler);
			}
		} else {
			__OSSetInterruptHandler(0x19, DbgHandler);
			__OSUnmaskInterrupts(0x40);
		}
	}

	return TRUE;
}

BOOL HIOInitEx(s32 chan, u32 dev, HIOCallback callback)
{
	if (dev != 0 && (chan != 0 || dev != 2)) {
		return FALSE;
	}

	if (Chan != -1) {
		return TRUE;
	}

	Dev = dev;
	return HIOInit(chan, callback);
}

BOOL HIOReadMailbox(u32* word)
{
	int err;
	u32 cmd;

	if (Chan == -1 || CheckConsoleType() == 0) {
		return FALSE;
	}

	if (EXILock(Chan, Dev, 0) == 0) {
		return FALSE;
	}

	if (EXISelect(Chan, Dev, 4) == 0) {
		EXIUnlock(Chan);
		return FALSE;
	}

	cmd = 0x60000000;
	err = 0;
	err |= !EXIImm(Chan, &cmd, 2, 1, 0);
	err |= !EXISync(Chan);
	err |= !EXIImm(Chan, word, 4, 0, 0);
	err |= !EXISync(Chan);
	err |= !EXIDeselect(Chan);
	EXIUnlock(Chan);
	return !err;
}

BOOL HIOWriteMailbox(u32 word)
{
	int err;
	u32 cmd;

	if (Chan == -1 || CheckConsoleType() == 0) {
		return FALSE;
	}

	if (EXILock(Chan, Dev, 0) == 0) {
		return FALSE;
	}

	if (EXISelect(Chan, Dev, 4) == 0) {
		EXIUnlock(Chan);
		return FALSE;
	}

	cmd = (word & 0x1FFFFFFF) | 0xC0000000;
	err = 0;
	err |= !EXIImm(Chan, &cmd, 4, 1, 0);
	err |= !EXISync(Chan);
	err |= !EXIDeselect(Chan);
	EXIUnlock(Chan);
	return !err;
}

BOOL HIORead(u32 addr, void* buffer, s32 size)
{
	int err;
	u32 cmd;

	if (Chan == -1 || CheckConsoleType() == 0) {
		return FALSE;
	}

	if (EXILock(Chan, Dev, 0) == 0) {
		return FALSE;
	}

	if (EXISelect(Chan, Dev, 4) == 0) {
		EXIUnlock(Chan);
		return FALSE;
	}

	cmd = ((addr << 8) & 0x01FFFC00) | 0x20000000;
	err = 0;
	err |= !EXIImm(Chan, &cmd, 4, 1, 0);
	err |= !EXISync(Chan);
	err |= !EXIDma(Chan, buffer, size, 0, NULL);
	err |= !EXISync(Chan);
	err |= !EXIDeselect(Chan);
	EXIUnlock(Chan);
	return !err;
}

BOOL HIOWrite(u32 addr, void* buffer, s32 size)
{
	int err;
	u32 cmd;

	if (Chan == -1 || CheckConsoleType() == 0) {
		return FALSE;
	}

	if (EXILock(Chan, Dev, 0) == 0) {
		return FALSE;
	}

	if (EXISelect(Chan, Dev, 4) == 0) {
		EXIUnlock(Chan);
		return FALSE;
	}

	cmd = ((addr << 8) & 0x01FFFC00) | 0xA0000000;
	err = 0;
	err |= !EXIImm(Chan, &cmd, 4, 1, 0);
	err |= !EXISync(Chan);
	err |= !EXIDma(Chan, buffer, size, 1, NULL);
	err |= !EXISync(Chan);
	err |= !EXIDeselect(Chan);
	EXIUnlock(Chan);
	return !err;
}

BOOL HIOReadAsync(u32 addr, void* buffer, s32 size, HIOCallback callback)
{
	int err;
	u32 cmd;

	if (Chan == -1 || CheckConsoleType() == 0) {
		return FALSE;
	}

	RxCallback = callback;

	if (EXILock(Chan, Dev, 0) == 0) {
		return FALSE;
	}

	if (EXISelect(Chan, Dev, 4) == 0) {
		EXIUnlock(Chan);
		return FALSE;
	}

	cmd = ((addr << 8) & 0x01FFFC00) | 0x20000000;
	err = 0;
	err |= !EXIImm(Chan, &cmd, 4, 1, 0);
	err |= !EXISync(Chan);
	err |= !EXIDma(Chan, buffer, size, 0, RxHandler);
	return !err;
}

BOOL HIOWriteAsync(u32 addr, void* buffer, s32 size, HIOCallback callback)
{
	int err;
	u32 cmd;

	if (Chan == -1 || CheckConsoleType() == 0) {
		return FALSE;
	}

	TxCallback = callback;

	if (EXILock(Chan, Dev, 0) == 0) {
		return FALSE;
	}

	if (EXISelect(Chan, Dev, 4) == 0) {
		EXIUnlock(Chan);
		return FALSE;
	}

	cmd = ((addr << 8) & 0x01FFFC00) | 0xA0000000;
	err = 0;
	err |= !EXIImm(Chan, &cmd, 4, 1, 0);
	err |= !EXISync(Chan);
	err |= !EXIDma(Chan, buffer, size, 1, TxHandler);
	return !err;
}

BOOL HIOReadStatus(u32* status)
{
	int err;
	u32 cmd;

	if (Chan == -1 || CheckConsoleType() == 0) {
		return FALSE;
	}

	if (EXILock(Chan, Dev, 0) == 0) {
		return FALSE;
	}

	if (EXISelect(Chan, Dev, 4) == 0) {
		EXIUnlock(Chan);
		return FALSE;
	}

	cmd = 0x40000000;
	err = 0;
	err |= !EXIImm(Chan, &cmd, 2, 1, 0);
	err |= !EXISync(Chan);
	err |= !EXIImm(Chan, status, 4, 0, 0);
	err |= !EXISync(Chan);
	err |= !EXIDeselect(Chan);
	EXIUnlock(Chan);
	return !err;
}
