#include <aurora/aurora.h>
#include <aurora/dvd.h>
#include <aurora/main.h>
#include <dolphin/dvd.h>
#include <musyx/musyx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc_platform.h"

static void logCallback(AuroraLogLevel level, const char* module, const char* message, unsigned int len)
{
	fprintf(level >= LOG_ERROR ? stderr : stdout, "[%s] %.*s\n", module, (int)len, message);
	if (level == LOG_FATAL) {
		fflush(stderr);
		abort();
	}
}

#ifdef VERSION_JP
#include "jp_assets.h"
ATTRIBUTE_ALIGN(32) unsigned char ninLogo[0x3B61];
ATTRIBUTE_ALIGN(32) unsigned char errmsgTex[0x5BD41];

static bool loadEmbeddedTextures(void)
{
	s32 size;
	const u8* dol = DVDGetDOLLocation(&size);
	if (!dol || size < 0 || (size_t)size < 0xEBD60 + sizeof(errmsgTex))
		return false;
	memcpy(ninLogo, dol + 0xE2780, sizeof(ninLogo));
	memcpy(errmsgTex, dol + 0xEBD60, sizeof(errmsgTex));
	return true;
}
#endif

static void shutdownGame(void)
{
	doshin_debug_shutdown();
	if (sndIsInstalled())
		sndQuit();
	aurora_dvd_close();
	aurora_shutdown();
}

void doshin_quit(void)
{
	shutdownGame();
	exit(EXIT_SUCCESS);
}

static int runGame(void)
{
	const DVDDiskID* id = DVDGetCurrentDiskID();
	if (memcmp(id->gameName, DOSHIN_VERSION, 4) || memcmp(id->company, &DOSHIN_VERSION[4], 2)) {
		fprintf(stderr, "Expected " DOSHIN_VERSION ", got %.4s%.2s.\n", id->gameName, id->company);
		return EXIT_FAILURE;
	}
#ifdef VERSION_JP
	if (!loadEmbeddedTextures()) {
		fprintf(stderr, "Could not read the Japanese logo and message textures.\n");
		return EXIT_FAILURE;
	}
#endif
	fprintf(stderr, "Starting " DOSHIN_VERSION "\n");
	return doshin_main();
}

int main(int argc, char* argv[])
{
	const char* path = NULL;
	for (int i = 1; i < argc; ++i) {
		if (strcmp(argv[i], "--dvd") == 0 && i + 1 < argc)
			path = argv[++i];
		else {
			fprintf(stderr, "Usage: %s [--dvd <disc image>]\n", argv[0]);
			return EXIT_FAILURE;
		}
	}
	AuroraConfig config = {
		.appName = "Doshin the Giant",
		.userPath = getenv("DOSHIN_USER_PATH"),
		.logCallback = logCallback,
		.emulateXfb = true,
		.windowWidth = 960,
		.windowHeight = 720,
		.mem1Size = MEM1_DEFAULT_SIZE,
		.mem2Size = ARAM_DEFAULT_SIZE,
	};
	if (getenv("DOSHIN_HEADLESS") && atoi(getenv("DOSHIN_HEADLESS")))
		config.surface.type = AURORA_SURFACE_HEADLESS;
	aurora_initialize(argc, argv, &config);
	if (path ? !aurora_dvd_open(path) :
	    !aurora_dvd_open("orig/" DOSHIN_VERSION "/disc.rvz") && !aurora_dvd_open(DOSHIN_DEFAULT_DVD)) {
		fprintf(stderr, "Cannot open %s. Use --dvd <disc image> for " DOSHIN_VERSION ".\n",
		        path ? path : DOSHIN_DEFAULT_DVD);
		aurora_shutdown();
		return EXIT_FAILURE;
	}
	doshin_debug_init();
	int result = runGame();
	shutdownGame();
	return result;
}
