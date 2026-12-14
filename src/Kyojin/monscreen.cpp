#include "Kyojin/monscreen.hpp"

#include "Kyojin/camera.hpp"
#include "Kyojin/controller.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/musyxmgr.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/shape.hpp"
#include "Kyojin/shapes.hpp"
#include "Kyojin/stats.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/texture.hpp"
#include "Kyojin/town.hpp"
#include "Kyojin/txtstream.hpp"
#include "Kyojin/window.hpp"

#include <dolphin/gx.h>

extern unsigned int monumentsLove[];
extern unsigned int monumentsHate[];
extern int monumentOrder2[];
extern int allStatsOR(int);
extern Stats* getGameStats(bool);

inline void ShapeNode::drawAt(Gfx& gfx, Vector3 pos, float angle, float scale)
{
	Matrix scaling, pitch, yaw, translation, transform;
	PSMTXIdentity(transform.m);
	PSMTXTrans(translation.m, pos.x, pos.y, pos.z);
	PSMTXConcat(transform.m, translation.m, transform.m);
	PSMTXRotRad(yaw.m, 'y', angle);
	PSMTXConcat(transform.m, yaw.m, transform.m);
	PSMTXRotRad(pitch.m, 'x', -1.5705f);
	PSMTXConcat(transform.m, pitch.m, transform.m);
	PSMTXScale(scaling.m, scale, scale, scale);
	PSMTXConcat(transform.m, scaling.m, transform.m);
	gfx.useMatrix(&transform);
	gfx.drawShape(shape);
}

inline ShapeNode::ShapeNode(unsigned int id)
{
	shape = shpMgr.getShape(id);
	if (!shape)
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "monscreen.cpp", 24, "shp");
	rotation = 0.0f;
	position.x = 0.0f;
	position.y = 0.0f;
	position.z = 0.0f;
}

inline int MonumentGameMode::monumentCount(int index)
{
	int count = 0;
	if (loveMask & (1u << index))
		count++;
	if (hateMask & (1u << index))
		count++;
	return count;
}

inline int MonumentGameMode::monumentType(int index)
{
	if (index & 1) {
		if (hateMask & (1u << (index >> 1)))
			return 2;
	} else if (loveMask & (1u << (index >> 1))) {
		return 1;
	}
	return 0;
}

bool MonumentGameMode::init(int mode)
{
	if (BasicGameMode::init(mode)) {
		preview = sys->openWindow("3d", "cube", 0, 0, 129, 82);
		camera = new Camera;
		Camera* cam = camera;
		cam->fov = 60.0f;
		cam->nearZ = 1.0f;
		cam->farZ = 20000.0f;
		cam->top = 0.3325f;
		cam->bottom = -0.3325f;
		cam->left = -0.5f;
		cam->right = 0.5f;
		cam->type = 0;
		PSMTXIdentity(cam->view.m);
		const float farZ = cam->farZ;
		const float nearZ = cam->nearZ;
		const float right = cam->right;
		const float left = cam->left;
		const float bottom = cam->bottom;
		const float top = cam->top;
		C_MTXFrustum((Mtx44Ptr)cam->proj.m, top, bottom, left, right, nearZ, farZ);
		preview->camera = camera;
		for (int i = 0; i < 16; i++) {
			love[i] = new ShapeNode(monumentsLove[i + 1]);
			hate[i] = new ShapeNode(monumentsHate[i + 1]);
		}
		flags[0] = new ShapeNode('fla1');
		flags[1] = new ShapeNode('fla2');
		flags[2] = new ShapeNode('fla3');
		flags[3] = new ShapeNode('fla4');
		if (mode == 13) {
			loveMask = allStatsOR(34);
			hateMask = allStatsOR(35);
		} else {
			getGameStats(false);
			loveMask = gameOptions.loveMask;
			hateMask = gameOptions.hateMask;
		}
		showInfo = false;
		scroll = 0;
		screen = 0;
		controller = sys->getController(0);
		sndMgr->playStereoGroup(18, 0.5f);
		return true;
	}
	return false;
}

void MonumentGameMode::initGfx(Gfx& gfx)
{
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures");
	sys->changeDir(dir.str);
	selectionTexture = gfx.loadTexture("mnmntlst.tpl");
	infoTexture = gfx.loadTexture("memtxt.tpl");
}

void MonumentGameMode::draw(Gfx& gfx)
{
	switch (screen) {
	case 0:
		drawSelect(gfx);
		break;
	case 1:
		drawDetails(gfx);
		break;
	}
}

void MonumentGameMode::drawInfo(Gfx& gfx, int index)
{
	if (index > 30)
		index = 30;

	Material shade;
	shade.colour.set(0, 0, 0, 150);
	shade.type = 2;
	gfx.useMaterial(&shade);

	short height = 385;
	short width = 490;
	short y = 45;
	short x = 75;
	gfx.drawRectangle(x, y, width, height);

	infoTexture->tile = index;
	Material text;
	text.addTexture(infoTexture);
	text.mode = 2;
	text.type = 2;
	gfx.useMaterial(&text);

	Texture::Tile tile = {1, 0, 0, 0, 0};
	tile.y0 = scroll;
	tile.x1 = 480;
	tile.y1 = scroll + 375;
	int pressed = sys->getController(0)->buttons;
	int held = sys->getController(0)->held;
	if ((held & 0x8002) && scroll < infoTexture->getHeight() - 375)
		scroll++;
	if ((held & 0x4001) && scroll > 0)
		scroll--;
	if (pressed & 0x20)
		showInfo = false;
	infoTexture->drawTile(gfx, &tile, 80, 50, 1.0f, 1.0f);
}

void MonumentGameMode::drawDetails(Gfx& gfx)
{
	Matrix translation, rotateX, rotateY, view;
	PSMTXIdentity(view.m);
	Vector3 up(0.0f, 1.0f, 0.0f);
	PSMTXRotAxisRad(rotateY.m, &up, yaw);
	PSMTXConcat(view.m, rotateY.m, view.m);
	Vector3 right(1.0f, 0.0f, 0.0f);
	PSMTXRotAxisRad(rotateX.m, &right, pitch);
	PSMTXConcat(view.m, rotateX.m, view.m);
	PSMTXTrans(translation.m, 0.0f, 200.0f, 1000.0f);
	PSMTXConcat(view.m, translation.m, view.m);

	Vector3 eye(view.m[0][3], view.m[1][3], view.m[2][3]);
	yaw += controller->subStickX / 2000.0f;
	pitch -= controller->subStickY / 2000.0f;
	if (pitch > 0.0f)
		pitch = 0.0f;
	if (pitch < -0.7853981633974483)
		pitch = -0.7853982f;

	ShapeNode** shapes = (selection & 1) ? hate : love;
	if (controller->buttons & 0x20) {
		sndMgr->playFX(0, false, 0);
		if (showInfo)
			showInfo = false;
		else
			screen = 0;
	}
	if ((controller->buttons & 0x10) && !showInfo) {
		sndMgr->playFX(0, false, 0);
		showInfo = true;
	}

	preview->w = 640;
	preview->h = 480;
	preview->x = 0;
	preview->y = 0;
	preview->scene = 0;
	preview->draw();

	Vector3 target;
	target.set(0.0f, 200.0f, 0.0f);
	camera->setLookAt(eye, target);
	gfx.setCamera(camera);
	light.colour = Colour::WHITE;
	light.type = 1;
	light.pos = eye;
	gfx.resetLights();
	gfx.addLight(&light);
	gfx.loadLights();

	Vector3 monumentPos(-200.0f, 0.0f, 0.0f);
	shapes[selection >> 1]->drawAt(gfx, monumentPos, 0.0f, 3.0f);
	int types[4];
	int order = monumentOrder2[(selection >> 1) + 1];
	Town::getFlagTypes(types, order & 1, order & 2, order & 4, order & 8);
	Vector3 flagPos(200.0f, 0.0f, 0.0f);
	for (int i = 0; i < 4; i++) {
		flags[types[i]]->drawAt(gfx, flagPos, 0.0f, 5.0f);
		flagPos.x += 50.0f;
	}
	if (showInfo) {
		window->draw();
		drawInfo(gfx, selection);
	}
}

void MonumentGameMode::drawSelect(Gfx& gfx)
{
	Material background;
	background.addTexture(selectionTexture);
	background.mode = 2;
	background.blend = 0;
	gfx.useMaterial(&background);
	gfx.drawRectangle(0.0f, 0.0f, 640.0f, 480.0f);
	gfx.useMaterial(gfx.material);

	Material border;
	int width = 133;
	int height = 86;
	border.blend = 0;
	gfx.useMaterial(&border);

	for (int i = 0; i < 32; i++) {
		int index = i >> 1;
		int count = monumentCount(index);
		if (count) {
			int x = (index & 3) * width + 56;
			int y = (index >> 2) * height + 50;
			if (i == selection)
				gfx.setColour(Colour::DKGREY);
			else
				gfx.setColour(Colour::BLACK);
			if (count == 1) {
				gfx.drawRectangle(x, y, width, height);
			} else {
				gfx.beginPrim(1, 1, 3);
				if (i & 1) {
					int right = x + width;
					gfx.primPos(right, y, 0.0f);
					y += height;
					gfx.primPos(right, y, 0.0f);
					gfx.primPos(x, y, 0.0f);
				} else {
					gfx.primPos(x, y, 0.0f);
					gfx.primPos(x + width, y, 0.0f);
					gfx.primPos(x, y + height, 0.0f);
				}
				gfx.endPrim();
			}
		}
	}

	GXSetLineWidth(36, GX_TO_ZERO);
	int index = selection >> 1;
	int columnX = (index & 3) * width + 56;
	int rowY = (index >> 2) * height + 50;
	float x = float(columnX) - 3.0f;
	float y = float(rowY) - 3.0f;
	gfx.setColour(Colour::WHITE);
	if (monumentCount(selection >> 1) <= 1) {
		gfx.drawFrame(x, y, width, height);
	} else {
		gfx.beginPrim(1, 4, 4);
		if (selection & 1) {
			float right = float(columnX + width) - 3.0f;
			gfx.primPos(right, y, 0.0f);
			float bottom = float(rowY + height) - 3.0f;
			gfx.primPos(right, bottom, 0.0f);
			gfx.primPos(x, bottom, 0.0f);
			gfx.primPos(right, y, 0.0f);
		} else {
			gfx.primPos(x, y, 0.0f);
			gfx.primPos(float(columnX + width) - 3.0f, y, 0.0f);
			gfx.primPos(x, float(rowY + height) - 3.0f, 0.0f);
			gfx.primPos(x, y, 0.0f);
		}
		gfx.endPrim();
	}
	GXSetLineWidth(6, GX_TO_ZERO);

	int step = monumentCount(selection >> 1) <= 1 ? 2 : 1;
	int next = selection;
	int pressed = controller->buttons;
	if (pressed & 0x1004)
		next -= step;
	if (pressed & 0x2008)
		next += step;
	if ((pressed & 0x4001) && next - 8 >= 0)
		next -= 8;
	if ((pressed & 0x8002) && next + 8 < 32)
		next += 8;
	if (monumentCount(next >> 1) == 1) {
		if (!(next & 1) && monumentType(next) != 1)
			next |= 1;
		if ((next & 1) && monumentType(next) != 2)
			next &= ~1;
	}
	if (next < 0)
		next = 0;
	if (next > 31)
		next = 31;
	if (next != selection) {
		selection = next;
		sndMgr->playFX(0, false, 0);
	}

	pressed = controller->buttons;
	if (pressed & 0x20) {
		state = 2;
		if (pad4 == 13)
			state = 6;
		return;
	}
	if (monumentCount(selection >> 1) && (pressed & 0x10)) {
		sndMgr->playFX(0, false, 0);
		screen = 1;
		pitch = 0.0f;
		yaw = 0.0f;
		showInfo = false;
		scroll = 0;
	}

	Material model;
	gfx.useMaterial(&model);
	preview->w = 133;
	preview->h = 86;
	for (int i = 0; i < 32; i++) {
		int index = i >> 1;
		int type = monumentType(i);
		if (type) {
			float x = (index & 3) * width + 56;
			float y = (index >> 2) * height + 50;
			float distance;
			if (monumentCount(index) > 1) {
				if (i & 1) {
					x += 26.0f;
					y += 17.0f;
				} else {
					x -= 26.0f;
					y -= 17.0f;
				}
				distance = 2000.0f;
			} else {
				distance = 1000.0f;
			}

			preview->scene = 0;
			preview->x = x + 2.0f;
			preview->y = y + 2.0f;
			preview->draw();

			Vector3 eye(0.0f, 200.0f, distance);
			Vector3 target;
			target.set(0.0f, 200.0f, 0.0f);
			camera->setLookAt(eye, target);
			gfx.setCamera(camera);
			light.colour = Colour::WHITE;
			light.type = 1;
			light.pos = eye;
			gfx.resetLights();
			gfx.addLight(&light);
			gfx.loadLights();
			if (type == 1)
				love[index]->draw(gfx);
			else
				hate[index]->draw(gfx);
		}
	}
}

inline void ShapeNode::draw(Gfx& gfx)
{
	rotation += 0.01;
	drawAt(gfx, position, rotation, 5.0f);
}
