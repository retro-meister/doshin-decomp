#include "pc_platform.h"
#include "audio.h"
#include <SDL3/SDL.h>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/pad.h>
#include <dolphin/vi.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <utility>
#include <vector>

struct Input {
	u32 first, last;
	PADStatus pad;
};

static std::vector<Input> inputs;
static const char* shots;
static u32 interval, limit, updates;
static FILE* timing;
static AuroraReadbackStream reader;
static u32 pending, width, height;
static std::thread writer;
static std::vector<u32> stateSaves, stateLoads;
static u32 stateLoaded;
bool doshin_uncapped;

static u32 option(const char* name, u32 fallback = 0)
{
	const char* value = std::getenv(name);
	if (!value)
		return fallback;
	char* end;
	unsigned long n = std::strtoul(value, &end, 10);
	if (*end || value == end || *value == '-' || n > UINT32_MAX) {
		std::fprintf(stderr, "Invalid %s value %s\n", name, value);
		std::exit(EXIT_FAILURE);
	}
	return static_cast<u32>(n);
}

static std::vector<u32> frameList(const char* name)
{
	std::vector<u32> frames;
	const char* value = std::getenv(name);
	while (value && *value) {
		char* end;
		unsigned long n = std::strtoul(value, &end, 10);
		if (end == value || *value == '-' || n > UINT32_MAX || (*end && *end != ',')) {
			std::fprintf(stderr, "Invalid %s value %s\n", name, std::getenv(name));
			std::exit(EXIT_FAILURE);
		}
		frames.push_back(static_cast<u32>(n));
		value = *end ? end + 1 : end;
	}
	return frames;
}

static bool takeFrame(std::vector<u32>& frames, u32 frame)
{
	for (auto it = frames.begin(); it != frames.end(); ++it) {
		if (*it == frame) {
			frames.erase(it);
			return true;
		}
	}
	return false;
}

static FILE* openFile(const char* path, const char* mode)
{
	FILE* file = std::fopen(path, mode);
	if (!file) {
		std::perror(path);
		std::exit(EXIT_FAILURE);
	}
	return file;
}

static void readScript(const char* path)
{
	static const struct { const char* name; u16 mask; } buttons[] = {
		{"A", PAD_BUTTON_A}, {"B", PAD_BUTTON_B}, {"X", PAD_BUTTON_X}, {"Y", PAD_BUTTON_Y},
		{"L", PAD_TRIGGER_L}, {"R", PAD_TRIGGER_R}, {"Z", PAD_TRIGGER_Z}, {"START", PAD_BUTTON_START},
		{"UP", PAD_BUTTON_UP}, {"DOWN", PAD_BUTTON_DOWN}, {"LEFT", PAD_BUTTON_LEFT}, {"RIGHT", PAD_BUTTON_RIGHT},
		{"-", 0}
	};
	FILE* file = openFile(path, "r");
	char line[256];
	for (int number = 1; std::fgets(line, sizeof(line), file); ++number) {
		Input step{};
		char names[80];
		int x = 0, y = 0, cx = 0, cy = 0;
		int n = std::sscanf(line, "%u %u %79s %d %d %d %d", &step.first, &step.last, names, &x, &y, &cx, &cy);
		if (line[0] == '#' || n == EOF)
			continue;
		bool valid = (n == 3 || n == 5 || n == 7) && step.first <= step.last;
		for (int axis : {x, y, cx, cy})
			valid &= axis >= -127 && axis <= 127;
		if (valid) {
			for (char* token = std::strtok(names, "+"); token; token = std::strtok(nullptr, "+")) {
				bool found = false;
				for (auto button : buttons) {
					if (!std::strcmp(token, button.name)) {
						step.pad.button |= button.mask;
						found = true;
					}
				}
				valid &= found;
			}
		}
		if (!valid) {
			std::fprintf(stderr, "%s:%d invalid pad input\n", path, number);
			std::exit(EXIT_FAILURE);
		}
		step.pad.stickX = x;
		step.pad.stickY = y;
		step.pad.substickX = cx;
		step.pad.substickY = cy;
		inputs.push_back(step);
	}
	std::fclose(file);
}

void doshin_debug_init()
{
	limit = option("DOSHIN_FRAMES");
	doshin_uncapped = option("DOSHIN_UNCAPPED") != 0;
	pcAudioOffline(doshin_uncapped);
	if (auto path = std::getenv("DOSHIN_INPUT"))
		readScript(path);
	if (auto path = std::getenv("DOSHIN_TIMING")) {
		timing = openFile(path, "w");
		std::fputs("retrace,ns,updates\n", timing);
	}
	stateSaves = frameList("DOSHIN_STATE_SAVE");
	stateLoads = frameList("DOSHIN_STATE_LOAD");
	shots = std::getenv("DOSHIN_SHOTS");
	interval = option("DOSHIN_SHOT_INTERVAL", DOSHIN_HZ);
	if (shots && interval) {
		SDL_CreateDirectory(shots);
		reader = AuroraReadbackCreateStream();
	}
}

void doshin_script_pad(PADStatus* pads)
{
	if (inputs.empty())
		return;
	u32 frame = VIGetRetraceCount();
	pads[0] = {};
	for (const auto& step : inputs)
		if (frame >= step.first && frame <= step.last)
			pads[0] = step.pad;
}

void doshin_capture()
{
	if (!reader || pending)
		return;
	u32 frame = VIGetRetraceCount();
	if (frame && frame % interval == 0 && AuroraReadbackCaptureColor(reader, frame, &width, &height))
		pending = frame;
}

static void writeShot(std::vector<u8> pixels, u32 frame, u32 w, u32 h, u32 generation)
{
	char path[1024];
	char suffix[16] = "";
	if (generation)
		std::snprintf(suffix, sizeof(suffix), "-%u", generation);
	for (std::size_t i = 3; i < pixels.size(); i += 4)
		pixels[i] = 0xFF;
	SDL_Surface* image = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, pixels.data(), w * 4);
#if SDL_VERSION_ATLEAST(3, 4, 0)
	std::snprintf(path, sizeof(path), "%s/%06u%s.png", shots, frame, suffix);
	bool ok = image && SDL_SavePNG(image, path);
#else
	std::snprintf(path, sizeof(path), "%s/%06u%s.bmp", shots, frame, suffix);
	bool ok = image && SDL_SaveBMP(image, path);
#endif
	if (!ok)
		SDL_Log("Screenshot: %s", SDL_GetError());
	SDL_DestroySurface(image);
}

static void saveShot()
{
	static std::vector<u8> pixels;
	pixels.resize(width * height * 4);
	AuroraReadbackDest dest{pending, pixels.data(), (u32)pixels.size()};
	if (!AuroraReadbackGet(reader, &dest, 1))
		return;
	if (writer.joinable())
		writer.join();
	writer = std::thread(writeShot, std::move(pixels), pending, width, height, stateLoaded);
	pending = 0;
}

void doshin_debug_shutdown()
{
	if (reader)
		AuroraReadbackDestroyStream(reader);
	if (writer.joinable())
		writer.join();
	if (timing)
		std::fclose(timing);
}

void doshin_count_update() { ++updates; }

void doshin_debug_state_loaded() { ++stateLoaded; }

void doshin_debug_frame(unsigned frame)
{
	if (pending)
		saveShot();
	if (timing)
		std::fprintf(timing, "%u,%llu,%u\n", frame, (unsigned long long)SDL_GetTicksNS(), updates);
	if (doshin_uncapped && frame) {
		static unsigned ticks;
		ticks += 200;
		while (ticks >= DOSHIN_HZ) {
			s16 block[PC_AUDIO_FRAMES * 2];
			pcAudioTick(block);
			ticks -= DOSHIN_HZ;
		}
	}
	if (takeFrame(stateSaves, frame))
		doshin_state_request(1);
	if (takeFrame(stateLoads, frame))
		doshin_state_request(2);
	if (limit && frame >= limit)
		doshin_quit();
}
