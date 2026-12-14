#include <dolphin/gx.h>
#include <dolphin/os/OSFont.h>
#include <imgui.h>
#include <cmath>

namespace {
constexpr int cellWidth = 16;
constexpr int cellHeight = 24;
constexpr int sheetWidth = 16 * cellWidth;
constexpr int sheetHeight = 16 * cellHeight;
alignas(32) u8 sheet[sheetWidth * sheetHeight];
s32 advances[256];

void setPixel(int x, int y, u8 alpha)
{
	int block = (y / 4) * (sheetWidth / 8) + x / 8;
	sheet[block * 32 + (y % 4) * 8 + x % 8] = alpha;
}
}

u16 OSGetFontEncode() { return OS_FONT_ENCODE_ANSI; }

BOOL OSInitFont(OSFontHeader* header)
{
	ImFontAtlas atlas;
	ImFontConfig config;
	config.SizePixels = 20;
	config.RasterizerMultiply = 1.5f;
	config.OversampleH = config.OversampleV = 1;
	ImFont* font = atlas.AddFontDefault(&config);
	unsigned char* pixels;
	int width, height;
	atlas.GetTexDataAsAlpha8(&pixels, &width, &height);
	if (!font || !pixels)
		return FALSE;

	*header = {};
	header->cellWidth = cellWidth;
	header->cellHeight = cellHeight;
	header->sheetWidth = sheetWidth;
	header->sheetHeight = sheetHeight;
	header->sheetFormat = GX_TF_I8;
	header->sheetSize = sizeof(sheet);
	for (int c = 0; c < 256; ++c) {
		const ImFontGlyph& glyph = *font->FindGlyph(c);
		advances[c] = std::lround(glyph.AdvanceX);
		if (!glyph.Visible)
			continue;
		const int x0 = std::lround(glyph.U0 * width);
		const int y0 = std::lround(glyph.V0 * height);
		const int x1 = std::lround(glyph.U1 * width);
		const int y1 = std::lround(glyph.V1 * height);
		for (int y = y0; y < y1; ++y) {
			for (int x = x0; x < x1; ++x) {
				int dx = x - x0 + std::lround(glyph.X0) + 1;
				int dy = y - y0 + std::lround(glyph.Y0);
				if (dx >= 0 && dx < cellWidth && dy >= 0 && dy < cellHeight)
					setPixel((c % 16) * cellWidth + dx, (c / 16) * cellHeight + dy, pixels[y * width + x]);
			}
		}
	}
	return TRUE;
}

char* OSGetFontWidth(const char* str, s32* width)
{
	*width = advances[(u8)*str];
	return const_cast<char*>(str) + 1;
}

char* OSGetFontTexture(const char* str, void** image, s32* x, s32* y, s32* width)
{
	*image = sheet;
	*x = ((u8)*str % 16) * cellWidth;
	*y = ((u8)*str / 16) * cellHeight;
	return OSGetFontWidth(str, width);
}
