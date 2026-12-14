#include <aurora/aurora.h>
#include <aurora/event.h>
#include <aurora/main.h>
#include <dolphin/gx.h>

#include <stdio.h>
#include <stdlib.h>

static void logCallback(AuroraLogLevel level, const char* module, const char* message, unsigned int len)
{
	fprintf(level >= LOG_ERROR ? stderr : stdout, "[%s] %.*s\n", module, (int)len, message);
	if (level == LOG_FATAL) {
		fflush(stderr);
		abort();
	}
}

int main(int argc, char* argv[])
{
	AuroraConfig config = {
		.appName = "Doshin the Giant",
		.logCallback = logCallback,
		.mem1Size = MEM1_DEFAULT_SIZE,
		.mem2Size = ARAM_DEFAULT_SIZE,
	};
	aurora_initialize(argc, argv, &config);
	int running = 1;
	while (running) {
		const AuroraEvent* event = aurora_update();
		for (; event && event->type != AURORA_NONE; event++) {
			if (event->type == AURORA_EXIT) {
				running = 0;
			}
		}
		if (!running || !aurora_begin_frame()) {
			continue;
		}
		GXSetCopyClear((GXColor){ 0, 0, 0, 255 }, GX_MAX_Z24);
		aurora_end_frame();
	}
	aurora_shutdown();
	return 0;
}
