#include <aurora/aurora.h>
#include <aurora/dvd.h>
#include <aurora/event.h>
#include <aurora/main.h>
#include <dolphin/dvd.h>
#include <dolphin/gx/GXAurora.h>
#include <musyx/musyx.h>
#include <SDL3/SDL.h>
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

#ifdef VERSION_PAL
#define DISC_NAME "Doshin the Giant (Europe, " DOSHIN_VERSION ")"
#else
#define DISC_NAME "Kyojin no Doshin (Japan, " DOSHIN_VERSION ")"
#endif

typedef struct {
	SDL_AtomicInt done;
	char path[4096];
} DiscPick;

static bool openDisc(const char* path)
{
	if (!path[0] || !aurora_dvd_open(path))
		return false;
	const DVDDiskID* id = DVDGetCurrentDiskID();
	if (!memcmp(id->gameName, DOSHIN_VERSION, 4) && !memcmp(id->company, &DOSHIN_VERSION[4], 2))
		return true;
	aurora_dvd_close();
	return false;
}

static void discSetting(const char* userPath, char* file, size_t size)
{
	char* pref = userPath ? NULL : SDL_GetPrefPath(NULL, "Doshin the Giant");
	SDL_snprintf(file, size, "%sdisc-" DOSHIN_VERSION ".txt", userPath ? userPath : pref ? pref : "");
	SDL_free(pref);
}

static bool loadDiscSetting(const char* file, char* path, size_t size)
{
	size_t length;
	char* data = SDL_LoadFile(file, &length);
	if (!data)
		return false;
	SDL_strlcpy(path, data, size);
	SDL_free(data);
	path[strcspn(path, "\r\n")] = 0;
	return path[0] != 0;
}

static void SDLCALL discPicked(void* user, const char* const* files, int filter)
{
	DiscPick* pick = user;
	if (files && files[0])
		SDL_strlcpy(pick->path, files[0], sizeof(pick->path));
	SDL_SetAtomicInt(&pick->done, 1);
}

static bool pickDisc(char* path, size_t size)
{
	static const SDL_DialogFileFilter filters[] = {
		{ "GameCube disc images", "iso;gcm;rvz;wia;wbfs;ciso;gcz;nfs;tgc" },
	};
	DiscPick pick = { 0 };
	SDL_PropertiesID props = SDL_CreateProperties();
	SDL_SetPointerProperty(props, SDL_PROP_FILE_DIALOG_FILTERS_POINTER, (void*)filters);
	SDL_SetNumberProperty(props, SDL_PROP_FILE_DIALOG_NFILTERS_NUMBER, SDL_arraysize(filters));
	SDL_SetStringProperty(props, SDL_PROP_FILE_DIALOG_TITLE_STRING, "Select your " DISC_NAME " disc image");
	SDL_ShowFileDialogWithProperties(SDL_FILEDIALOG_OPENFILE, discPicked, &pick, props);
	SDL_DestroyProperties(props);
	while (!SDL_GetAtomicInt(&pick.done)) {
		for (const AuroraEvent* event = aurora_update(); event && event->type != AURORA_NONE; event++) {
			if (event->type == AURORA_EXIT)
				return false;
		}
		SDL_Delay(10);
	}
	SDL_strlcpy(path, pick.path, size);
	return path[0] != 0;
}

static bool findDisc(const char* arg, const char* userPath, bool headless)
{
	if (arg)
		return openDisc(arg);
	char file[4096];
	char path[4096];
	discSetting(userPath, file, sizeof(file));
	if (loadDiscSetting(file, path, sizeof(path)) && openDisc(path))
		return true;
	if (openDisc("orig/" DOSHIN_VERSION "/disc.rvz"))
		return true;
	while (!headless && pickDisc(path, sizeof(path))) {
		if (openDisc(path)) {
			SDL_strlcat(path, "\n", sizeof(path));
			SDL_SaveFile(file, path, SDL_strlen(path));
			return true;
		}
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Doshin the Giant",
		                         "That file is not a " DISC_NAME " disc image.", NULL);
	}
	return false;
}

static int runGame(void)
{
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
	doshin_state_fixed_image(argv);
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
	AuroraSetViewportPolicy(AURORA_VIEWPORT_FIT);
	if (!findDisc(path, config.userPath, config.surface.type == AURORA_SURFACE_HEADLESS)) {
		if (path)
			fprintf(stderr, "%s is not a " DISC_NAME " disc image.\n", path);
		else
			fprintf(stderr, "No " DISC_NAME " disc image selected. Use --dvd <disc image>.\n");
		aurora_shutdown();
		return EXIT_FAILURE;
	}
	doshin_debug_init();
	doshin_state_init();
	int result = runGame();
	shutdownGame();
	return result;
}
