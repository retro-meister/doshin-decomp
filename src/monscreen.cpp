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

inline void ShapeNode::drawAt(Gfx& gfx, Vector3 pos, float angle, float scale)
{
	Matrix transform;
	transform.identity();
	transform.translate(pos);
	transform.rotate('y', angle);
	transform.rotate('x', -1.5705f);
	transform.scale(scale);
	gfx.useMatrix(&transform);
	gfx.drawShape(shape);
}

inline ShapeNode::ShapeNode(unsigned int id)
{
	shape = shpMgr.getShape(id);
	if (!shape)
#ifdef VERSION_PAL
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "monscreen.cpp", 24, "shp");
#else
		sys->getLog(1)->printf("assert in %s (%d):\n %s\n", "monscreen.cpp", 15, "shp");
#endif
	rotation = 0.0f;
	position.x = 0.0f;
	position.y = 0.0f;
	position.z = 0.0f;
}

static inline bool hasMonument(int mask, int index)
{
	return (mask & (1u << index)) != 0;
}

inline int MonumentGameMode::monumentCount(int index)
{
	int count = 0;
	if (loveMask & (1 << index))
		count++;
	if (hateMask & (1u << index))
		count++;
	return count;
}

inline int MonumentGameMode::monumentType(int index)
{
	int bit = index >> 1;
	if (index & 1) {
		if (hasMonument(hateMask, bit))
			return 2;
	} else if (hasMonument(loveMask, bit)) {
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
			loveMask = allStatsOR(STAT_LOVEMON);
			hateMask = allStatsOR(STAT_HATEMON);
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
#ifdef VERSION_PAL
	Path dir;
	dir = gameOptions.getLangDir("/doshin/textures");
	sys->changeDir(dir.str);
	selectionTexture = gfx.loadTexture("mnmntlst.tpl");
	infoTexture = gfx.loadTexture("memtxt.tpl");
#else
	selectionTexture = gfx.loadTexture("/doshin/textures/mnmntlst.tpl");
	infoTexture = gfx.loadTexture("/doshin/textures/memtxt.tpl");
#endif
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
	if ((held & (BTN_DOWN | BTN_STICK_DOWN)) && scroll < infoTexture->getHeight() - 375)
		scroll++;
	if ((held & (BTN_UP | BTN_STICK_UP)) && scroll > 0)
		scroll--;
	if (pressed & BTN_B)
		showInfo = false;
	infoTexture->drawTile(gfx, &tile, 80, 50, 1.0f, 1.0f);
}

#ifdef TARGET_PC
static inline void rotateAxis(Matrix& view, Vector3 axis, float angle)
#else
static inline void rotateAxis(Matrix& view, Vector3& axis, float angle)
#endif
{
	Matrix rotation;
	PSMTXRotAxisRad(rotation.m, &axis, angle);
	PSMTXConcat(view.m, rotation.m, view.m);
}

static inline void lookAtMonument(MonumentGameMode& mode, Vector3& eye)
{
	Vector3 target;
	target.set(0.0f, 200.0f, 0.0f);
	mode.camera->setLookAt(eye, target);
}

void MonumentGameMode::drawDetails(Gfx& gfx)
{
	Matrix view;
	view.identity();
	rotateAxis(view, Vector3(0.0f, 1.0f, 0.0f), yaw);
	rotateAxis(view, Vector3(1.0f, 0.0f, 0.0f), pitch);
	view.translate(Vector3(0.0f, 200.0f, 1000.0f));

	Vector3 eye;
	view.getPos(eye);
	yaw += controller->subStickX / 2000.0f;
	pitch -= controller->subStickY / 2000.0f;
	if (pitch > 0.0f)
		pitch = 0.0f;
	if (pitch < -0.7853981633974483)
		pitch = -0.7853982f;

	ShapeNode** shapes = (selection & 1) ? hate : love;
	if (controller->buttons & BTN_B) {
		sndMgr->playFX(0, false, 0);
		if (showInfo)
			showInfo = false;
		else
			screen = 0;
	}
	if ((controller->buttons & BTN_A) && !showInfo) {
		sndMgr->playFX(0, false, 0);
		showInfo = true;
	}

	preview->w = 640;
	preview->h = 480;
	preview->x = 0;
	preview->y = 0;
	preview->scene = 0;
	preview->draw();

	lookAtMonument(*this, eye);
	gfx.setCamera(camera);
	light.colour = Colour::WHITE;
	light.type = 1;
	light.pos = eye;
	gfx.resetLights();
	gfx.addLight(&light);
	gfx.loadLights();

	shapes[selection >> 1]->drawAt(gfx, Vector3(-200.0f, 0.0f, 0.0f), 0.0f, 3.0f);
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

static inline Vector2 gridPos(int index, int width, int height)
{
	return Vector2((index & 3) * width + 56, (index >> 2) * height + 50);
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

	int width = 133;
	int height = 86;
	Material border;
	border.blend = 0;
	gfx.useMaterial(&border);

	for (int i = 0; i < 32; i++) {
		int index = i >> 1;
		int count = monumentCount(index);
		if (count) {
			Vector2 pos = gridPos(index, width, height);
			if (i == selection)
				gfx.setColour(Colour::DKGREY);
			else
				gfx.setColour(Colour::BLACK);
			if (count == 1) {
				gfx.drawRectangle(pos.x, pos.y, width, height);
			} else {
				gfx.beginPrim(1, 1, 3);
				if (i & 1) {
					gfx.primPos(pos.x + width, pos.y, 0.0f);
					gfx.primPos(pos.x + width, pos.y + height, 0.0f);
					gfx.primPos(pos.x, pos.y + height, 0.0f);
				} else {
					gfx.primPos(pos.x, pos.y, 0.0f);
					gfx.primPos(pos.x + width, pos.y, 0.0f);
					gfx.primPos(pos.x, pos.y + height, 0.0f);
				}
				gfx.endPrim();
			}
		}
	}

	GXSetLineWidth(36, GX_TO_ZERO);
	int index = selection >> 1;
	Vector2 pos = gridPos(index, width, height);
	pos.x -= 3.0f;
	pos.y -= 3.0f;
	gfx.setColour(Colour::WHITE);
	if (monumentCount(selection >> 1) <= 1) {
		gfx.drawFrame(pos.x, pos.y, width, height);
	} else {
		gfx.beginPrim(1, 4, 4);
		if (selection & 1) {
			gfx.primPos(pos.x + width, pos.y, 0.0f);
			gfx.primPos(pos.x + width, pos.y + height, 0.0f);
			gfx.primPos(pos.x, pos.y + height, 0.0f);
			gfx.primPos(pos.x + width, pos.y, 0.0f);
		} else {
			gfx.primPos(pos.x, pos.y, 0.0f);
			gfx.primPos(pos.x + width, pos.y, 0.0f);
			gfx.primPos(pos.x, pos.y + height, 0.0f);
			gfx.primPos(pos.x, pos.y, 0.0f);
		}
		gfx.endPrim();
	}
	GXSetLineWidth(6, GX_TO_ZERO);

	int step;
	if (monumentCount(selection >> 1) <= 1)
		step = 2;
	else
		step = 1;
	int next = selection;
#ifdef VERSION_PAL
	int buttons = controller->buttons;
#else
	int buttons = controller->buttons | controller->repeatButtons;
#endif
	if (buttons & (BTN_LEFT | BTN_STICK_LEFT))
		next -= step;
	if (buttons & (BTN_RIGHT | BTN_STICK_RIGHT))
		next += step;
	if ((buttons & (BTN_UP | BTN_STICK_UP)) && next - 8 >= 0)
		next -= 8;
	if ((buttons & (BTN_DOWN | BTN_STICK_DOWN)) && next + 8 < 32)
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

	if (controller->buttons & BTN_B) {
		state = 2;
		if (pad4 == 13)
			state = 6;
		return;
	}
	if (monumentCount(selection >> 1) && (controller->buttons & BTN_A)) {
		sndMgr->playFX(0, false, 0);
		screen = 1;
		pitch = 0.0f;
		yaw = 0.0f;
		showInfo = false;
		scroll = 0;
	}

	Material model;
	float shiftX = 26.0f;
	float shiftY = 17.0f;
	gfx.useMaterial(&model);
	preview->w = width;
	preview->h = height;
	for (int i = 0; i < 32; i++) {
		int type = monumentType(i);
		int index = i >> 1;
		if (type) {
			Vector2 pos = gridPos(index, width, height);
			float distance;
			float nearDist = 1000.0f;
			float farDist = 2000.0f;
			if (monumentCount(index) > 1) {
				if (i & 1) {
					pos.x += shiftX;
					pos.y += shiftY;
				} else {
					pos.x -= shiftX;
					pos.y -= shiftY;
				}
				distance = farDist;
			} else {
				distance = nearDist;
			}

			preview->scene = 0;
			preview->x = pos.x + 2.0f;
			preview->y = pos.y + 2.0f;
			preview->draw();

			float eyeX = 0.0f;
			float eyeY = 200.0f;
			Vector3 eye(eyeX, eyeY, distance);
			lookAtMonument(*this, eye);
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
