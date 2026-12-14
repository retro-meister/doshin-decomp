#include "pc_gx.h"
#include "pc_platform.h"
#include "Kyojin/cubegfx.hpp"
#include <aurora/aurora.h>
#include <aurora/event.h>
#include <SDL3/SDL.h>
#include <vector>

namespace {
constexpr u32 width = 640, height = 448;
u32 pixels[height][width];
bool alphaUpdate;
}

bool doshin_capture_efb()
{
	const auto stream = AuroraReadbackCreateStream();
	u32 w, h;
	if (!AuroraReadbackCaptureColor(stream, 0, &w, &h)) {
		AuroraReadbackDestroyStream(stream);
		return false;
	}
	aurora_end_frame_no_present();
	std::vector<u8> rgba(w * h * 4);
	AuroraReadbackDest dest{0, rgba.data(), (u32)rgba.size()};
	const auto deadline = SDL_GetTicks() + 3000;
	while (!AuroraReadbackGet(stream, &dest, 1) && SDL_GetTicks() < deadline)
		aurora_wait_for_gpu_progress();
	AuroraReadbackDestroyStream(stream);
	while (!aurora_begin_frame()) {
		for (const AuroraEvent* e = aurora_update(); e && e->type != AURORA_NONE; ++e)
			if (e->type == AURORA_EXIT)
				doshin_quit();
		SDL_Delay(10);
	}
	aurora_preserve_frame();
	if (!dest.found)
		return false;
	for (u32 y = 0; y < height; ++y) {
		const u32 sy = (2 * y + 1) * h / (2 * cubeGfx.renderMode.efbHeight);
		for (u32 x = 0; x < width; ++x) {
			const u32 sx = (2 * x + 1) * w / (2 * cubeGfx.renderMode.fbWidth);
			const u8* p = &rgba[4 * (sy * w + sx)];
			pixels[y][x] = 0xff000000u | (p[0] << 16) | (p[1] << 8) | p[2];
		}
	}
	return true;
}

void GXPeekARGB(u16 x, u16 y, u32* color)
{
	*color = x < width && y < height ? pixels[y][x] : 0;
}

void GXPokeARGB(u16 x, u16 y, u32 color)
{
	if (x < width && y < height)
		pixels[y][x] = alphaUpdate ? color : (pixels[y][x] & 0xff000000u) | (color & 0xffffff);
}

void GXPokeAlphaUpdate(GXBool enable) { alphaUpdate = enable; }

void GXPokeBlendMode(GXBlendMode mode, GXBlendFactor, GXBlendFactor, GXLogicOp)
{
	if (mode != GX_BM_NONE)
		SDL_Log("Unsupported EFB poke blend mode %d", mode);
}

void GXPokeZMode(GXBool compare, GXCompare, GXBool update)
{
	if (compare || update)
		SDL_Log("Unsupported EFB poke depth test or write");
}

void doshin_copy_card_icon(void* data)
{
	auto* dst = static_cast<u8*>(data);
	for (u32 y = 0; y < 32; ++y) {
		for (u32 x = 0; x < 32; ++x) {
			const u32 col = pixels[y][x];
			const u16 rgb = 0x8000 | ((col >> 9) & 0x7c00) | ((col >> 6) & 0x3e0) | ((col >> 3) & 0x1f);
			const u32 offset = ((y / 4 * 8 + x / 4) * 16 + y % 4 * 4 + x % 4) * 2;
			dst[offset] = rgb >> 8;
			dst[offset + 1] = rgb;
		}
	}
}
