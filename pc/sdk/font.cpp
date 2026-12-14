#ifdef VERSION_PAL
#include <dolphin/gx.h>
#include <dolphin/os/OSFont.h>
#include <SDL3/SDL_endian.h>
#include <cstring>
#include <initializer_list>

namespace {
constexpr u8 font[] = {
#include "font_western.inc"
};

OSFontHeader* header;
u8* sheet;

u32 word(u32 offset)
{
	u32 value;
	std::memcpy(&value, font + offset, sizeof(value));
	return SDL_Swap32BE(value);
}

void decodeYay0(u8* dst)
{
	const u32 size = word(4);
	u32 link = word(8), data = word(12), mask = 16;
	u32 pos = 0;
	while (pos < size) {
		u8 flags = font[mask++];
		for (int bit = 0x80; bit && pos < size; bit >>= 1) {
			if (flags & bit) {
				dst[pos++] = font[data++];
			} else {
				u16 pair = (font[link] << 8) | font[link + 1];
				link += 2;
				u32 src = pos - (pair & 0xfff) - 1;
				int count = pair >> 12;
				count = count ? count + 2 : font[data++] + 18;
				while (count--)
					dst[pos++] = dst[src++];
			}
		}
	}
}

int glyph(const char* str)
{
	const u8 c = *str;
	return c >= header->firstChar && c <= header->lastChar ? c - header->firstChar : 0;
}
}

u16 OSGetFontEncode() { return OS_FONT_ENCODE_ANSI; }

BOOL OSInitFont(OSFontHeader* h)
{
	auto* bytes = reinterpret_cast<u8*>(h);
	decodeYay0(bytes);
	for (u16* field : {&h->fontType, &h->firstChar, &h->lastChar, &h->invalChar, &h->ascent,
	                   &h->descent, &h->width, &h->leading, &h->cellWidth, &h->cellHeight,
	                   &h->sheetFormat, &h->sheetColumn, &h->sheetRow, &h->sheetWidth,
	                   &h->sheetHeight, &h->widthTable})
		*field = SDL_Swap16BE(*field);
	h->sheetSize = SDL_Swap32BE(h->sheetSize);
	h->sheetImage = SDL_Swap32BE(h->sheetImage);
	h->sheetFullSize = SDL_Swap32BE(h->sheetFullSize);
	header = h;
	const u8 colors[] = {h->c0, h->c1, h->c2, h->c3};
	sheet = bytes + ((h->sheetImage + 31) & ~31u);
	for (int i = h->sheetFullSize / 2 - 1; i >= 0; --i) {
		u8 src = bytes[h->sheetImage + i];
		sheet[2 * i] = (colors[src >> 6] & 0xf0) | (colors[(src >> 4) & 3] & 0xf);
		sheet[2 * i + 1] = (colors[(src >> 2) & 3] & 0xf0) | (colors[src & 3] & 0xf);
	}
	return TRUE;
}

char* OSGetFontWidth(const char* str, s32* width)
{
	if (*str && width)
		*width = reinterpret_cast<u8*>(header)[header->widthTable + glyph(str)];
	return const_cast<char*>(str) + (*str != 0);
}

char* OSGetFontTexture(const char* str, void** image, s32* x, s32* y, s32* width)
{
	*image = *str ? sheet : nullptr;
	const int index = glyph(str);
	*x = (index % header->sheetColumn) * header->cellWidth;
	*y = (index / header->sheetColumn) * header->cellHeight;
	return OSGetFontWidth(str, width);
}
#endif
