#include "Kyojin/comments.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/controller.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/musyxmgr.hpp"

static Texture::Tile heightLoveTiles[31] = {
	{ 1, 3, 3, 98, 22 },
	{ 2, 100, 3, 319, 22 },
	{ 3, 3, 24, 307, 43 },
	{ 4, 3, 46, 249, 65 },
	{ 5, 3, 66, 222, 86 },
	{ 6, 3, 88, 345, 107 },
	{ 7, 3, 108, 297, 128 },
	{ 8, 3, 129, 260, 149 },
	{ 9, 3, 150, 270, 170 },
	{ 10, 3, 171, 324, 191 },
	{ 11, 3, 192, 232, 212 },
	{ 12, 3, 213, 169, 233 },
	{ 13, 3, 234, 217, 254 },
	{ 14, 171, 213, 336, 233 },
	{ 15, 3, 255, 270, 275 },
	{ 16, 3, 276, 195, 296 },
	{ 17, 3, 297, 244, 317 },
	{ 18, 196, 276, 346, 296 },
	{ 19, 3, 318, 249, 338 },
	{ 20, 3, 339, 260, 359 },
	{ 21, 3, 360, 313, 380 },
	{ 22, 3, 381, 249, 401 },
	{ 23, 3, 402, 238, 422 },
	{ 24, 3, 423, 222, 443 },
	{ 25, 3, 444, 270, 464 },
	{ 26, 3, 465, 329, 485 },
	{ 27, 3, 486, 190, 506 },
	{ 28, 3, 507, 286, 527 },
	{ 29, 3, 528, 201, 548 },
	{ 30, 3, 549, 308, 569 },
	{ 0, 0, 0, 0, 0 },
};
static Texture::Tile humanLoveTiles[31] = {
	{ 1, 320, 3, 453, 23 },
	{ 2, 308, 24, 442, 44 },
	{ 3, 3, 570, 275, 590 },
	{ 4, 223, 66, 464, 86 },
	{ 5, 298, 108, 469, 128 },
	{ 6, 271, 150, 441, 170 },
	{ 7, 261, 129, 464, 149 },
	{ 8, 325, 171, 474, 191 },
	{ 9, 218, 234, 475, 254 },
	{ 10, 346, 88, 474, 108 },
	{ 11, 250, 46, 416, 66 },
	{ 12, 223, 423, 480, 443 },
	{ 13, 3, 591, 383, 611 },
	{ 14, 3, 612, 292, 632 },
	{ 15, 234, 192, 464, 212 },
	{ 16, 3, 633, 319, 653 },
	{ 17, 3, 654, 351, 674 },
	{ 18, 3, 675, 276, 695 },
	{ 19, 3, 696, 276, 716 },
	{ 20, 337, 213, 455, 233 },
	{ 21, 239, 402, 489, 422 },
	{ 22, 271, 255, 437, 275 },
	{ 23, 314, 360, 480, 380 },
	{ 24, 330, 465, 474, 485 },
	{ 25, 245, 297, 475, 317 },
	{ 26, 347, 276, 481, 296 },
	{ 27, 250, 318, 346, 338 },
	{ 28, 261, 339, 448, 359 },
	{ 29, 309, 549, 453, 569 },
	{ 30, 384, 591, 486, 611 },
	{ 0, 0, 0, 0, 0 },
};
static Texture::Tile natureLoveTiles[31] = {
	{ 1, 455, 3, 813, 23 },
	{ 2, 250, 381, 452, 401 },
	{ 3, 443, 24, 758, 44 },
	{ 4, 417, 45, 770, 65 },
	{ 5, 347, 318, 512, 338 },
	{ 6, 191, 486, 485, 506 },
	{ 7, 271, 444, 484, 464 },
	{ 8, 202, 528, 507, 548 },
	{ 9, 287, 507, 512, 527 },
	{ 10, 277, 570, 523, 590 },
	{ 11, 294, 612, 511, 632 },
	{ 12, 352, 654, 570, 674 },
	{ 13, 277, 675, 582, 695 },
	{ 14, 277, 696, 577, 716 },
	{ 15, 465, 66, 759, 86 },
	{ 16, 320, 633, 561, 653 },
	{ 17, 438, 255, 806, 275 },
	{ 18, 475, 88, 747, 108 },
	{ 19, 514, 318, 759, 338 },
	{ 20, 470, 108, 747, 128 },
	{ 21, 465, 129, 781, 149 },
	{ 22, 444, 150, 785, 170 },
	{ 23, 476, 171, 781, 191 },
	{ 24, 583, 675, 818, 695 },
	{ 25, 562, 633, 823, 653 },
	{ 26, 513, 612, 818, 632 },
	{ 27, 449, 339, 866, 359 },
	{ 28, 524, 570, 786, 590 },
	{ 29, 513, 507, 785, 527 },
	{ 30, 456, 213, 824, 233 },
	{ 0, 0, 0, 0, 0 },
};
static Texture::Tile walkLoveTiles[31] = {
	{ 1, 508, 528, 791, 548 },
	{ 2, 749, 88, 968, 108 },
	{ 3, 578, 696, 813, 716 },
	{ 4, 772, 45, 952, 65 },
	{ 5, 466, 193, 684, 213 },
	{ 6, 476, 234, 765, 254 },
	{ 7, 454, 550, 859, 570 },
	{ 8, 482, 276, 797, 296 },
	{ 9, 476, 297, 781, 317 },
	{ 10, 482, 361, 806, 381 },
	{ 11, 492, 403, 757, 423 },
	{ 12, 486, 444, 774, 464 },
	{ 13, 572, 654, 844, 674 },
	{ 14, 486, 486, 791, 506 },
	{ 15, 487, 591, 744, 611 },
	{ 16, 792, 381, 969, 401 },
	{ 17, 481, 423, 759, 443 },
	{ 18, 760, 66, 963, 86 },
	{ 19, 475, 465, 785, 485 },
	{ 20, 455, 382, 789, 402 },
	{ 21, 749, 108, 963, 128 },
	{ 22, 759, 402, 993, 422 },
	{ 23, 782, 129, 963, 149 },
	{ 24, 3, 717, 291, 737 },
	{ 25, 786, 150, 968, 170 },
	{ 26, 294, 717, 570, 737 },
	{ 27, 572, 717, 876, 737 },
	{ 28, 3, 738, 270, 758 },
	{ 29, 271, 738, 543, 758 },
	{ 30, 545, 738, 817, 758 },
	{ 0, 0, 0, 0, 0 },
};
static Texture::Tile actionLoveTiles[31] = {
	{ 1, 760, 24, 957, 44 },
	{ 2, 3, 759, 287, 779 },
	{ 3, 288, 759, 678, 779 },
	{ 4, 745, 592, 995, 612 },
	{ 5, 782, 172, 952, 192 },
	{ 6, 679, 759, 930, 779 },
	{ 7, 777, 445, 978, 465 },
	{ 8, 761, 319, 998, 337 },
	{ 9, 3, 780, 259, 800 },
	{ 10, 261, 780, 549, 800 },
	{ 11, 808, 255, 989, 275 },
	{ 12, 760, 423, 994, 443 },
	{ 13, 551, 780, 823, 800 },
	{ 14, 3, 801, 259, 821 },
	{ 15, 814, 3, 980, 23 },
	{ 16, 261, 801, 539, 821 },
	{ 17, 541, 801, 855, 821 },
	{ 18, 3, 822, 270, 842 },
	{ 19, 271, 822, 527, 842 },
	{ 20, 529, 822, 812, 842 },
	{ 21, 782, 297, 969, 317 },
	{ 22, 766, 234, 985, 254 },
	{ 23, 3, 843, 312, 863 },
	{ 24, 315, 843, 555, 863 },
	{ 25, 797, 277, 931, 295 },
	{ 26, 556, 843, 849, 863 },
	{ 27, 3, 864, 248, 884 },
	{ 28, 250, 864, 528, 884 },
	{ 29, 529, 864, 801, 884 },
	{ 30, 686, 193, 957, 213 },
	{ 0, 0, 0, 0, 0 },
};

#ifdef VERSION_PAL
static inline int clampInt(int v, int min, int max)
{
	if (v < min) v = min;
	if (v > max) v = max;
	return v;
}
#else
static inline int loveIndex(int v)
{
	v /= 3;
	if (v < 0) v = 0;
	if (v > 29) v = 29;
	return v;
}
#endif

bool CommentsGameMode::init(int mode)
{
	if (BasicGameMode::init(mode)) {
	timer = 0;
	line = 0;
	for (int i = 0; i < 5; i++) {
		fade[i] = 0.0f;
		tiles[i] = 0;
	}

	Stats& stats = gameStats[1];
	stats.calcLoveValues();

#ifdef VERSION_PAL
	int v = stats.heightLove;
	v /= 3;
	v = clampInt(v, 0, 29);
	tiles[0] = &heightLoveTiles[v];
	values[0] = v;

	v = stats.humanLove;
	v /= 3;
	v = clampInt(v, 0, 29);
	tiles[1] = &humanLoveTiles[v];
	values[1] = v;

	v = stats.natureLove;
	v /= 3;
	v = clampInt(v, 0, 29);
	tiles[2] = &natureLoveTiles[v];
	values[2] = v;

	v = stats.walkLove;
	v /= 3;
	v = clampInt(v, 0, 29);
	tiles[3] = &walkLoveTiles[v];
	values[3] = v;

	v = stats.actionLove;
	v /= 3;
	v = clampInt(v, 0, 29);
	tiles[4] = &actionLoveTiles[v];
	values[4] = v;
#else
	tiles[0] = &heightLoveTiles[loveIndex(stats.heightLove)];
	tiles[1] = &humanLoveTiles[loveIndex(stats.humanLove)];
	tiles[2] = &natureLoveTiles[loveIndex(stats.natureLove)];
	tiles[3] = &walkLoveTiles[loveIndex(stats.walkLove)];
	tiles[4] = &actionLoveTiles[loveIndex(stats.actionLove)];
#endif

	sndMgr->playStereoGroup(18, 0.5f);
	return true;
	}
	return false;
}

void CommentsGameMode::initGfx(Gfx& gfx)
{
#ifdef VERSION_PAL
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures/comment");
	sys->changeDir(dir.str);
	background = gfx.loadTexture("cmntbg.tpl");
	text = gfx.loadTexture("cmntmsg.tpl");
#else
	background = gfx.loadTexture("/doshin/textures/comment/cmntbg01.tpl");
	text = gfx.loadTexture("/doshin/textures/comment/cmntmsg.tpl");
#endif
}

void CommentsGameMode::draw(Gfx& gfx)
{
	Material mat;
#ifdef VERSION_JP
	char padding[4];
#endif
	mat.addTexture(background);
	mat.mode = 2;
	gfx.useMaterial(&mat);
	gfx.drawRectangle(32.0f, 0.0f, background->getWidth(), background->getHeight());

	if (timer++ >= 120) {
		line++;
		timer = 0;
	}
	if (line > 4) {
		line = 4;
	}
	fade[line] += 0.01;
	if (fade[line] > 1.0f) {
		fade[line] = 1.0f;
	}

	int y = 30;
	for (int i = 0; i <= 4; i++) {
		drawLine(gfx, i, y);
	}

	if (line >= 4) {
		if (sys->getController(0)->buttons & 0x810) {
			state = 2;
		}
	}
	if (sys->getController(0)->buttons & 0x800) {
		state = 2;
	}
}
