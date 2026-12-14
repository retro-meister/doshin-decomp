#include "Kyojin/showmsg.hpp"
#include "Kyojin/phoscreen.hpp"

#include "Kyojin/controller.hpp"
#include "Kyojin/filestream.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/main.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/texture.hpp"
#include "Kyojin/txtstream.hpp"

#include <stdio.h>
#include <string.h>

extern "C" int read_JPEG(void*, int, void*, int);
extern "C" int write_JPEG(void*, int, int, void*, int, int);

#ifdef VERSION_PAL
static char commentsJP[2][32] = {"\x8b\x90\x90\x6c\x82\xcc\x83\x68\x83\x56\x83\x93", "\x8e\xca\x90\x5e\x83\x66\x81\x5b\x83\x5e"};
static char commentsEN[2][32] = {"Doshin the Giant", "Photo Data"};
static char commentsDE[2][32] = {"Doshin the Giant", "Foto"};
static char commentsIT[2][32] = {"Doshin the Giant", "Dati Foto"};
static char commentsES[2][32] = {"Doshin the Giant", "Foto"};
static char commentsFR[2][32] = {"Doshin the Giant", "Photo"};
#endif

Texture::Tile msgTiles[3] = {{1, 0, 0, 169, 24}, {2, 0, 24, 46, 46}, {3, 73, 24, 185, 49}};
#ifdef VERSION_PAL
Texture::Tile msgTilesEN[3] = {{1, 0, 0, 138, 18}, {2, 0, 21, 137, 35}, {3, 0, 36, 118, 49}};
#endif

inline bool PhotoGameMode::checkCard()
{
	int result = sys->getCardStatus(0);
	if (result != 0) {
		sys->getLog(0)->printf("Photo card fail: %d\n", result);
		int message = sys->mountCards(true);
		if (message != 0) {
			sys->askMsg(message, 0);
			state = 2;
			if (pad4 == 15)
				state = 6;
			return true;
		}
	}
	return false;
}

void Photo::init(int w, int h)
{
	reset(w, h);
}

void Photo::grab(Gfx& gfx)
{
#ifdef VERSION_PAL
	const int widthLine = 83;
	const int heightLine = 84;
#else
	const int widthLine = 33;
	const int heightLine = 34;
#endif
	if (width != 320)
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "phoscreen.cpp", widthLine, "width == 320");
	if (height != 224)
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "phoscreen.cpp", heightLine, "height == 224");
	sys->getLog(0)->printf("Grabbing photo %dx%d.\n", width, height);
	int x;
	int iconY, iconX;
#ifdef TARGET_PC
	unsigned char* dst = doshin_array<unsigned char>(width * height * 3);
#else
	unsigned char* dst = new unsigned char[width * height * 3];
#endif
	rawData = dst;
	int y;
	int columnStep;
	int row, rowStep;

#ifdef VERSION_PAL
	for (int wait = 0; wait < 10; wait++)
#endif
		gfx.waitDrawDone();

	columnStep = 640 / width;
	rowStep = 448 / height;
	for (y = 0; y < 448; y += rowStep) {
		for (x = 0; x < 640; x += columnStep) {
			Colour pixel = gfx.getPixel(x, y);
			dst[0] = pixel.r;
			dst[1] = pixel.g;
			dst[2] = pixel.b;
			dst += 3;
		}
	}
	row = 0;
	for (iconY = 0; iconY < 448; iconY += 14, row++) {
		int col = 0;
		for (iconX = 0; iconX < 640; iconX += 20, col++) {
			Colour pixel = gfx.getPixel(iconX, iconY);
			gfx.setPixel(pixel, col, row);
		}
	}
	gfx.copyTexture(gfx.cardIcon, 0, 0, 32, 32, 4);
}

void Photo::writeJPEG(Stream& stream, int capacity)
{
	if (!rawData)
#ifdef VERSION_PAL
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "phoscreen.cpp", 132, "rawData");
#else
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "phoscreen.cpp", 80, "rawData");
#endif
	int size;
	int quality;
	for (quality = 100; quality != 0; quality--) {
		sys->resetHeap(2);
		int previousHeap = sys->useHeap(2);
		size = write_JPEG(rawData, width, height, tmpSaveBuf, capacity, quality);
		sys->useHeap(previousHeap);
		if (size <= capacity)
			break;
	}
	if (quality == 0)
		throw NoSpaceError();
	stream.write(tmpSaveBuf, size);
	sys->getLog(0)->printf("jpeg size: %d bytes, quality = %d\n", size, quality);
}

static void logWritingPhoto(int width, int height)
{
	sys->getLog(0)->printf("Writing Photo %dx%d\n", width, height);
}

static void logReadingPhoto(int width, int height)
{
	sys->getLog(0)->printf("Reading Photo %dx%d\n", width, height);
}

void Photo::readJPEG(Stream& stream, int size)
{
	MemStream decoded;
	decoded.allocate(320 * 224 * 3);
	MemStream jpeg;
	char padding[8];
	if (size != 0) {
		jpeg.allocate(size);
	} else {
		jpeg.buffer = 0;
		jpeg.length = 0;
	}
	loaded = 0;
	stream.read(jpeg.buffer, jpeg.length);
	if (!texture)
		texture = sys->getGfx().createTexture(4, width, height, 0);

	sys->resetHeap(2);
	int columnSkip, rowSkip;
	int previousHeap = sys->useHeap(2);
	int result = read_JPEG(jpeg.buffer, jpeg.length, decoded.buffer, decoded.length);
	sys->useHeap(previousHeap);
	if (result) {
		loaded = 1;
		columnSkip = (320 / width - 1) * 3;
		rowSkip = (224 / height - 1) * 960;
		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				Colour colour;
				colour.r = decoded.Stream::readByte();
				colour.g = decoded.Stream::readByte();
				colour.b = decoded.Stream::readByte();
				colour.a = 255;
				texture->setPixel(colour, x, y);
				decoded.position += columnSkip;
			}
			decoded.position += rowSkip;
		}
		texture->invalidate();
	}
#ifdef TARGET_PC
	doshin_free(jpeg.buffer);
	doshin_free(decoded.buffer);
#else
	::operator delete(jpeg.buffer);
	::operator delete(decoded.buffer);
#endif
}

void Photo::free()
{
	if (rawData) {
#ifdef TARGET_PC
		doshin_free(rawData);
#else
		delete[] rawData;
#endif
		rawData = 0;
	}
}

PhotoFileHandler::PhotoFileHandler(char* name, Photo* image)
{
	init(name);
	addSection(32768);

#ifdef VERSION_PAL
	int format = 3;
	char* title;
	char* description;
	switch (gameOptions.language) {
	case 1:
		title = commentsJP[0];
		description = commentsJP[1];
		break;
	case 5:
		title = commentsES[0];
		description = commentsES[1];
		break;
	case 6:
		title = commentsIT[0];
		description = commentsIT[1];
		break;
	case 3:
		title = commentsDE[0];
		description = commentsDE[1];
		format = 4;
		break;
	case 4:
		title = commentsFR[0];
		description = commentsFR[1];
		break;
	case 2:
	default:
		title = commentsEN[0];
		description = commentsEN[1];
		break;
	}
#else
	int format = 1;
	static char title[] = "\x8b\x90\x90\x6c\x82\xcc\x83\x68\x83\x56\x83\x93";
	static char description[] = "\x8e\xca\x90\x5e\x83\x66\x81\x5b\x83\x5e";
#endif
	TimeString time = sys->getTimeStr(format, 0);
	char banner[64];
	sprintf(banner, "%s %s", description, time.str);
	setBanner(title, banner, sys->getGfx().cardIcon);
	photo = image;
}

void PhotoFileHandler::readSection(Stream& stream, int section)
{
	if (!photo)
#ifdef VERSION_PAL
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "phoscreen.cpp", 313, "photo");
#else
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "phoscreen.cpp", 229, "photo");
#endif
	skipBanner(stream);
	int size = getSectionSize(section);
	photo->readJPEG(stream, size - bannerSize());
}

void PhotoFileHandler::writeSection(Stream& stream, int section)
{
	if (!photo)
#ifdef VERSION_PAL
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "phoscreen.cpp", 321, "photo");
#else
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "phoscreen.cpp", 237, "photo");
#endif
	writeBanner(stream);
	int size = getSectionSize(section);
	photo->writeJPEG(stream, size - bannerSize());
}

bool PhotoGameMode::init(int mode)
{
	if (BasicGameMode::init(mode) && checkSavePhoto(false) == 0) {
		pageStart = 0;
		loadedIndex = -1;
		photo.reset(320, 224);
		for (int i = 0; i < 12; i++)
			thumbnails[i].reset(160, 112);
		screen = 0;
		startLoadThumbs();
		selection = 0;
		sndMgr->playStereoGroup(18, 0.5f);
		return true;
	}
	return false;
}

void PhotoGameMode::initGfx(Gfx& gfx)
{
#ifdef VERSION_PAL
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures");
	sys->changeDir(dir.str);
	buttons = gfx.loadTexture("album1.tpl");
	if (gameOptions.isJapanese())
		buttons->setTiles(msgTiles);
	else
		buttons->setTiles(msgTilesEN);
	background = gfx.loadTexture("album2.tpl");
#else
	buttons = gfx.loadTexture("/doshin/textures/album1.tpl");
	buttons->setTiles(msgTiles);
	background = gfx.loadTexture("/doshin/textures/album2.tpl");
#endif
}

void PhotoGameMode::drawOverlay(Gfx& gfx)
{
	Material backing;
	backing.addTexture(background);
	backing.mode = 2;
	gfx.useMaterial(&backing);
	float height = background->getHeight();
	gfx.drawRectangle(162.0f, 390.0f, background->getWidth(), height);

	Material labels;
	labels.addTexture(buttons);
	labels.mode = 2;
	gfx.useMaterial(&labels);
	buttons->drawTile(gfx, 1, 30, 30, 1.0f, 1.0f);
#ifdef VERSION_PAL
	buttons->drawTile(gfx, 2, 290, 30, 1.0f, 1.0f);
#else
	buttons->drawTile(gfx, 2, 390, 30, 1.0f, 1.0f);
#endif
	buttons->drawTile(gfx, 3, 500, 30, 1.0f, 1.0f);

	gfx.curFont = &gfx.smallFont;
	gfx.useMaterial(gfx.material);

	int files = sys->getCardFreeBytes(0) / 32768;
	int maxFiles = sys->getCardFreeFiles(0);
	if (files < 0)
		files = 0;
	if (files > maxFiles)
		files = maxFiles;
	char text[32];
	sprintf(text, "%d", files);
	gfx.drawString(text, 445.0f, 30.0f);
}

bool PhotoGameMode::tryLoad(Photo* image, int index)
{
	if (index >= 0 && index < 127) {
		CardFileInfo info = sys->getCardFileInfo(index);
		if (strstr(info.name, ".JPG")) {
			PhotoFileHandler handler(info.name, image);
			if (!handler.check()) {
				sys->getLog(0)->printf("Corrupt JPG, deleting: %s\n", info.name);
				sys->deleteCardFile(info.name);
				return false;
			}
			handler.loadSection(0);
			if (image->loaded == 1) {
				loadedIndex = index;
				image->fileIndex = index;
				image->file = info;
				return true;
			}
			return false;
		}
	}
	return false;
}

static void playAlbumSound()
{
	sndMgr->playStereoGroup(18, 0.5f);
}

void PhotoGameMode::draw(Gfx& gfx)
{
	sys->mountCards(true);
	if (!checkCard()) {
		if (count == 0) {
			sys->showMsg(MSG_NO_PHOTOS, 120);
			state = 2;
			if (pad4 == 15)
				state = 6;
		} else {
			switch (screen) {
			case 0:
				drawThumbs(gfx);
				break;
			case 1:
				drawPhoto(gfx);
				break;
			}
			if (count != 0)
				drawOverlay(gfx);
		}
	}
}

void PhotoGameMode::startLoadThumbs()
{
	loading = true;
	loadedIndex = -1;
	scanned = -1;
	count = 0;
	for (int i = 0; i < 12; i++)
		thumbnails[i].fileIndex = -1;
	sys->showMsg(MSG_ACCESS_SAVE, 1);
	while (loading) {
		if (checkCard())
			return;
		if (scanned < 127 && count < 12) {
			scanned++;
			if (tryLoad(&thumbnails[count], pageStart + scanned))
				count++;
		} else {
			loading = false;
		}
	}
}

void PhotoGameMode::drawThumbs(Gfx& gfx)
{
	char padding[8];
	Controller* controller = sys->getController(0);
	if (controller->buttons & (BTN_B | BTN_START)) {
		state = 2;
		if (pad4 == 15) {
			if (controller->buttons & BTN_START)
				state = 5;
			else
				state = 6;
		}
	}
	if (count != 0) {
		Photo* selected = &thumbnails[selection];
		if (count && (controller->buttons & BTN_A)) {
			sndMgr->playFX(0, false, 0);
			if (tryLoad(&photo, selected->fileIndex))
				screen = 1;
		}

		int pressed = controller->buttons;
		int next = selection;
		if (pressed & (BTN_LEFT | BTN_STICK_LEFT))
			next--;
		if (pressed & (BTN_RIGHT | BTN_STICK_RIGHT))
			next++;
		if (pressed & (BTN_UP | BTN_STICK_UP))
			next -= 4;
		if (pressed & (BTN_DOWN | BTN_STICK_DOWN))
			next += 4;
		if (next < 0) {
			if (pageStart > 0) {
				pageStart -= 12;
				startLoadThumbs();
			} else {
				next = selection;
			}
			next = (next + 12) % 12;
		}
		if (next > count - 1) {
			if (count == 12) {
				if (pageStart < 127) {
					pageStart += 12;
					startLoadThumbs();
					if (count == 0) {
						pageStart -= 12;
						startLoadThumbs();
						next = selection;
					}
				}
			} else {
				next = selection;
			}
			next %= 12;
		}
		if (next < 0)
			next = 0;
		if (next > count - 1)
			next = count - 1;
		if (next != selection) {
			selection = next;
			sndMgr->playFX(0, false, 0);
		}
		if ((controller->buttons & BTN_Z) && selected->fileIndex >= 0) {
			if (sys->askMsg(MSG_ASK_DELETE, 0) != 0) {
				sys->deleteCardFile(selected->file.name);
				sys->showMsg(MSG_PHOTO_DELETED, 120);
				startLoadThumbs();
				if (count == 0) {
					pageStart -= 12;
					if (pageStart < 0)
						pageStart = 0;
					startLoadThumbs();
				}
			} else {
				startLoadThumbs();
			}
		} else {
			int thumbnailWidth = 140;
			int thumbnailHeight = 98;
			for (int i = 0; i < count; i++) {
				Photo& thumbnail = thumbnails[i];
				if (thumbnail.fileIndex >= 0) {
					int x = 35 + i % 4 * 144;
					int y = 70 + i / 4 * 102;
					Material image;
					image.addTexture(thumbnail.texture);
					image.mode = 2;
					gfx.useMaterial(&image);
					gfx.drawRectangle(x, y, thumbnailWidth, thumbnailHeight);
				}
			}

			int x = 35 + selection % 4 * 144;
			int y = 70 + selection / 4 * 102;
			Material frame;
			gfx.useMaterial(&frame);
			short w = thumbnailWidth + 2;
			short h = thumbnailHeight + 2;
			gfx.drawFrame(x - 1, y - 1, w, h);
			w += 2;
			h += 2;
			gfx.drawFrame(x - 2, y - 2, w, h);
		}
	}
}

void PhotoGameMode::drawPhoto(Gfx& gfx)
{
	Photo& current = photo;
	if (current.texture && loadedIndex >= 0) {
		Material image;
		image.addTexture(current.texture);
		image.mode = 2;
		gfx.useMaterial(&image);
		gfx.drawRectangle(160.0f, 112.0f, current.width, current.height);

		Material frame;
		gfx.useMaterial(&frame);
		for (int i = 0; i < 8; i++) {
			int shade = 255 - i * 32;
			gfx.setColour(Colour(shade, shade, shade, 255));
			gfx.drawFrame(160 - i, 112 - i, current.width + 2 * i, current.height + 2 * i);
		}
	} else {
		sys->showMsg("No file");
	}

	Controller* controller = sys->getController(0);
	if (controller->buttons & (BTN_A | BTN_B)) {
		screen = 0;
		sndMgr->playFX(0, false, 0);
	}

	int next = selection;
	if ((controller->buttons & (BTN_LEFT | BTN_STICK_LEFT)) && next > 0)
		next--;
	if ((controller->buttons & (BTN_RIGHT | BTN_STICK_RIGHT)) && next < count - 1)
		next++;
	if (selection != next) {
		sndMgr->playFX(0, false, 0);
		selection = next;
		tryLoad(&current, thumbnails[selection].fileIndex);
	}

	if ((controller->buttons & BTN_Z) && loadedIndex >= 0) {
		if (sys->askMsg(MSG_ASK_DELETE, 0) != 0) {
			sys->deleteCardFile(current.file.name);
			sys->showMsg(MSG_PHOTO_DELETED, 120);
			startLoadThumbs();
			if (count == 0) {
				pageStart -= 12;
				if (pageStart < 0)
					pageStart = 0;
				startLoadThumbs();
			}
			screen = 0;
		} else {
			startLoadThumbs();
		}
	}
}
