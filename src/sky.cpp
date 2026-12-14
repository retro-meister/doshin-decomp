#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <dolphin/gx.h>
#include "Kyojin/sky.hpp"
#include "Kyojin/camera.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/light.hpp"
#include "Kyojin/map.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/matrix.hpp"
#include "Kyojin/musyxmgr.hpp"

static inline void fadeColour(Colour& c, Colour& to, float f)
{
	c.r = f * (to.r - c.r) + c.r;
	c.g = f * (to.g - c.g) + c.g;
	c.b = f * (to.b - c.b) + c.b;
	c.a = f * (to.a - c.a) + c.a;
}

Sky::Sky()
{
	fogColour = Colour::RED;
	skyColour = Colour::LTBLUE;
}

void Sky::initGfx(Gfx& g) {}

void Sky::setFog(Gfx& g, float scale)
{
	if (doshCam->outside) {
		Colour c = fogColour;
		c *= Colour(20, 20, 100, 255);
		g.setFog(10, 4000, c);
	} else {
		float t = sun->timeInSeconds();
		float start = 13000.0f;
		if (t < 240.0f) {
			start = t / 240.0f * start;
		}
		Colour c = skyColour;
		c.a = 0;
		g.setFog(start * scale, 18000.0f * scale, c);
	}
}

void Sky::draw(Gfx& g)
{
	mat.flags = 1;
	mat.blend = 0;
	mat.colour = Colour::WHITE;
	Camera* old = g.getCamera();
	float w = g.viewW;
	float h = g.viewH;
	Vector3 sp = sun->light.pos;
	PSMTXMultVec(old->view.m, &sp, &sp);
	if (sp.z <= 0.0f) {
		g.projectView(sp);
		sp.z = 0.0f;
	}
	cam.setOrtho(0.0f, h, 0.0f, w);
	g.setCamera(&cam);
	Matrix m;
	m.identity();
	g.loadMatrix(&m, true);
	float band;
	float horizon = 1.5 * -old->view.m[2][1] * h;
	g.useMaterial(&mat);
	if (horizon > 0.0f) {
		g.drawRectangleGrad(0.0f, 0.0f, w, horizon, fogColour, fogColour);
	}
	band = h / 2.0f;
	g.drawRectangleGrad(0.0f, horizon, w, band, fogColour, skyColour);
	g.drawRectangleGrad(0.0f, band + horizon, w, 2.0f * h, skyColour, skyColour);
	char pad[44];
	sun->drawFlare(g, sp);
	g.setCamera(old);
}

Sun::Sun()
{
	time = 0.0f;
	sunPos.x = 50000.0f;
	sunPos.y = 50000.0f;
	sunPos.z = 50000.0f;

	Colour fogDawn(226, 232, 255, 255);
	Colour fogDay(40, 80, 160, 255);
	Colour fogDusk(40, 100, 180, 255);
	Colour fogSunset(243, 126, 0, 255);
	Colour fogNight(0, 0, 32, 255);
	Colour skyDawn(255, 234, 173, 255);
	Colour skyDay(100, 140, 205, 255);
	Colour skyDusk(140, 140, 160, 255);
	Colour skySunset(255, 212, 79, 255);
	Colour skyNight(0, 0, 74, 255);
	Colour lightDay(255, 255, 255, 255);
	Colour lightDusk(200, 150, 150, 255);
	Colour lightNight(100, 80, 80, 255);
	Colour sunDawn(255, 150, 50, 255);
	Colour sunDusk(255, 255, 100, 255);
	Colour sunDay(255, 255, 255, 255);
	Colour sunNight(255, 0, 0, 255);

	skyRamp.add(skyDawn);
	skyRamp.add(skyDay);
	skyRamp.add(skyDay);
	skyRamp.add(skyDusk);
	skyRamp.add(skySunset);
	skyRamp.add(skyNight);
	skyRamp.add(skyNight);
	skyRamp.add(skyDawn);

	fogRamp.add(fogDawn);
	fogRamp.add(fogDay);
	fogRamp.add(fogDay);
	fogRamp.add(fogDusk);
	fogRamp.add(fogSunset);
	fogRamp.add(fogNight);
	fogRamp.add(fogNight);
	fogRamp.add(fogDawn);

	lightRamp.add(lightDay);
	lightRamp.add(lightDay);
	lightRamp.add(lightDay);
	lightRamp.add(lightDusk);
	lightRamp.add(lightNight);
	lightRamp.add(lightNight);
	lightRamp.add(lightNight);
	lightRamp.add(lightNight);
	lightRamp.add(lightDay);

	sunRamp.add(sunDawn);
	sunRamp.add(sunDusk);
	sunRamp.add(sunDay);
	sunRamp.add(sunDusk);
	sunRamp.add(sunNight);
	sunRamp.add(sunNight);
	sunRamp.add(sunNight);
	sunRamp.add(sunNight);

	skyCol14C.set(50, 0, 0, 255);
	fogCol14C.set(0, 0, 0, 255);
	lightCol14C.set(150, 100, 100, 255);
	sunCol14C.set(255, 0, 0, 255);
	skyCol150.set(50, 50, 50, 255);
	fogCol150.set(150, 150, 150, 255);
	lightCol150.set(150, 150, 150, 255);
	sunCol150.set(255, 255, 255, 0);
	jashinMode = false;
	visible = false;
	fade14C = 0.0f;
	fade150 = 0.0f;
	speed = 4.537037e-6f;
	lunchTime = false;
	dinnerTime = false;
	afterLunch = false;
	night = false;
}

float Sun::timeInSeconds()
{
	return time / speed / 60.0f;
}

void Sun::setTimeInSeconds(float secs)
{
	time = 60.0f * speed * secs;
}

static inline void lerpColour(Colour& dst, Colour& from, Colour& to, float f)
{
	dst.r = f * (to.r - from.r) + from.r;
	dst.g = f * (to.g - from.g) + from.g;
	dst.b = f * (to.b - from.b) + from.b;
	dst.a = f * (to.a - from.a) + from.a;
}

static inline void sampleColour(Colour& dst, ColourRamp& ramp, float t)
{
	int last = ramp.num - 1;
	float f = t * last;
	int i = f;
	float frac = f - i;
	lerpColour(dst, ramp.cols[i], ramp.cols[i + 1], frac);
}

void Sun::update()
{
	time += speed;
	if (time > 0.8) {
		time = 0.8f;
	}
	float ang = 2.0 * (PI * time);
	float t = time;
	char buf[64];
	sprintf(buf, "Time: %d min, %d secs, %1.2fD", (int)(timeInSeconds() / 60.0f), (int)timeInSeconds() % 60, darkness());
	Colour skyc, fogc, lightc, sunc, cloudc;
	sampleColour(skyc, skyRamp, t);
	sampleColour(fogc, fogRamp, t);
	sampleColour(lightc, lightRamp, t);
	sampleColour(sunc, sunRamp, t);
	cloudc = Colour::WHITE;
	if (fade150 > 0.0f) {
		fadeColour(skyc, skyCol150, fade150);
		fadeColour(fogc, fogCol150, fade150);
		fadeColour(lightc, lightCol150, fade150);
		fadeColour(sunc, sunCol150, fade150);
		fadeColour(cloudc, skyCol150, fade150);
	}
	if (visible) {
		fade150 += 1.0f / 600.0f;
		if (fade150 > 1.0f) {
			fade150 = 1.0f;
		}
	} else {
		fade150 -= 1.0f / 600.0f;
		if (fade150 < 0.0f) {
			fade150 = 0.0f;
		}
	}
	int s = time / speed / 60.0f;
	lunchTime = s > 900 && s < 960;
	dinnerTime = s > 1620 && s < 1740;
	afterLunch = s >= 960;
	night = s >= 1800;
	int stream = 0;
	if (s >= 1770.0) {
		stream = 2;
	} else if (visible) {
		stream = 1;
	}
	sndMgr->setEnvStream(stream);
	if (fade14C > 0.0f) {
		fadeColour(skyc, skyCol14C, fade14C);
		fadeColour(fogc, fogCol14C, fade14C);
		fadeColour(lightc, lightCol14C, fade14C);
		fadeColour(sunc, sunCol14C, fade14C);
	}
	if (jashinMode) {
		fade14C += 1.0f / 180.0f;
		if (fade14C > 1.0f) {
			fade14C = 1.0f;
		}
	} else {
		fade14C -= 1.0f / 180.0f;
		if (fade14C < 0.0f) {
			fade14C = 0.0f;
		}
	}
	cloudc.a = 255.0f * (1.0f - darkness());
	sky->cloudColour = cloudc;
	sky->skyColour = skyc;
	sky->fogColour = fogc;
	light.colour = lightc;
	sun->mat.colour = sunc;
	light.ambient = lightc;
	light.ambient *= Colour(60, 60, 60, 60);
	light.ambient.a = 255;
	sunPos.x = cosf(ang) * 50000.0f;
	sunPos.y = sinf(ang) * 50000.0f;
	sunPos.z = 10.0f;
	light.pos = sunPos;
	lightMgr->addLight(&light);
}

void Sun::initGfx(Gfx& g)
{
	mat.blend = 0;
	mat.colour.set(255, 255, 100, 255);
	Texture* tex = g.loadTexture("/doshin/textures/sun.tpl");
	mat.addTexture(tex);
	mat.mode = 4;
	mat.type = 2;
}

void Sun::draw(Gfx& g) {}

void Sun::drawFlare(Gfx& g, Vector3& sp)
{
	cosf(2.0 * (PI * time));
	if (sp.z > 0.0f) {
		return;
	}
	static float th[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	th[0] += 0.004f;
	th[1] -= 0.004f;
	th[2] += 0.006f;
	th[3] -= 0.006f;
	float size = g.viewW / 8.0f;
	g.useMaterial(&mat);
	g.drawRectangle(sp.x - size / 2.0f, sp.y - size / 2.0f, size, size);
}

Texture* Cloud::clTex[4];

void Cloud::loadTextures(Gfx& g)
{
	clTex[0] = g.loadTexture("/doshin/shapes/clo/clo10.tpl");
	clTex[1] = g.loadTexture("/doshin/shapes/clo/clo20.tpl");
	clTex[2] = g.loadTexture("/doshin/shapes/clo/clo30.tpl");
	clTex[3] = g.loadTexture("/doshin/shapes/clo/clo40.tpl");
}

Cloud::Cloud() : Object('clou')
{
	flags |= OBJ_SORTED;
}

void Cloud::initGfx(Gfx& g)
{
	tex = clTex[rand() & 3];
	radius = 4000.0f;
	pos.x = ((rand() & 0x7ff) - 1024) * 40;
	pos.z = ((rand() & 0x7ff) - 1024) * 40;
	pos.y = (rand() & 0x7ff) + 3000;
	update();
}

void Cloud::update()
{
	float d = 5.0f * ((5048.0f - pos.y) / 2048.0f);
	pos.x += d;
	if (pos.x > map->max.x) {
		pos.x -= map->max.x - map->min.x;
	}
	if (pos.x < map->min.x) {
		pos.x += map->max.x - map->min.x;
	}
	map->updateObject(this);
}

void Cloud::draw(Gfx& g)
{
	if (onScreen(g)) {
		Material m;
		m.colour = sky->cloudColour;
		int a;
		if (dist > 4000.0f) {
			a = 255.0f - (dist - 4000.0f) / 62.0f;
		} else {
			a = dist / 15.0f;
		}
		a = a * m.colour.a / 256;
		if (a > 255) {
			a = 255;
		}
		if (a > 0) {
			m.colour.a = a;
			m.addTexture(tex);
			m.type = 2;
			m.mode = 3;
			g.useMaterial(&m);
			Matrix mtx;
			mtx.identity();
			mtx.translate(pos);
			g.rotToView(&mtx);
			float w = 4000.0f;
			float h = 2000.0f;
			g.useTexture(tex, 0);
			g.loadMatrix(&mtx, true);
			g.drawRectangle(-w / 2.0f, h, w, -h);
		}
	}
}

void LightMgr::reset()
{
	num = 0;
}

Light* LightMgr::getClosest(Vector3& p)
{
	if (num == 1) {
		return lights[0];
	}
	float best = 1e9f;
	best *= best;
	Light* closest = 0;
	for (int i = 0; i < num; i++) {
		Light* l = lights[i];
		Vector3 v = l->pos;
		float d = PSVECSquareDistance(&p, &l->pos);
		if (d < best) {
			best = d;
			closest = lights[i];
		}
	}
	if (closest && best > closest->farDist * closest->farDist) {
		closest = 0;
	}
	if (!closest && num != 0) {
		closest = lights[0];
	}
	return closest;
}

void LightMgr::addLight(Light* l)
{
	if (num < 32) {
		for (int i = 0; i < num; i++) {
			if (lights[i] == l) {
				return;
			}
		}
		lights[num++] = l;
	}
}

void LightMgr::draw(Gfx& g)
{
	g.resetLights();
	float range = 3000.0f;
	float d[32];
	for (int i = 0; i < num; i++) {
		Light* l = lights[i];
		d[i] = -1.0f;
		if (lights[i]->type != 1) {
			Vector3 p = l->pos;
			PSMTXMultVec(g.getViewMtx()->m, &p, &p);
#ifdef VERSION_PAL
			if (!(l->flags & 4))
#endif
			{
				if (p.z > range) {
					continue;
				}
				float minY = -range;
				Vector3 s(range, minY, p.z);
				g.projectView(s);
				s.x -= g.viewW / 2.0f;
				s.y -= g.viewH / 2.0f;
				Vector3 q = p;
				g.projectView(q);
				if (q.x < -s.x || q.x > g.viewW + s.x || q.y < -s.y || q.y > g.viewH + s.y) {
					continue;
				}
			}
			d[i] = PSVECMag(&p);
		} else {
			d[i] = 0.0f;
		}
	}
	for (int n = 0; n < 4; n++) {
		float best = 1e7f;
		int idx = -1;
		for (int i = 0; i < num; i++) {
			if (d[i] >= 0.0f && d[i] < best) {
				idx = i;
				best = d[i];
			}
		}
		if (idx >= 0) {
			g.addLight(lights[idx]);
			d[idx] = -1.0f;
		}
	}
	g.loadLights();
}

Stars::Stars()
{
	s1 = s2 = 0x14235465;
	timer = 0;
}

static inline float starRadius(float radius, const float& heightFraction)
{
	return radius * (1.0f - heightFraction);
}

static inline void drawStars(Gfx& g, Stars& stars, int count, float radius, float height, float base)
{
	g.beginPrim(1, 0, count);
	for (int j = 0; j < count; j++) {
		float rnd = stars.rnd() & 0xffff;
		float u = rnd / 65536.0f;
		float y = u * height;
		float r = starRadius(radius, u);
		float angle = stars.rnd() & 0xffff;
		float theta = (2.0 * PI / 65536.0) * angle;
		float a = base + theta;
		float s = sinf(a);
		float dir = -s;
		float x = r * dir;
		float c = cosf(a);
		float z = r * c;
		g.primPos(x, y, z);
	}
	g.endPrim();
}

void Stars::draw(Gfx& g)
{
	float dark = sun->darkness();
	if (dark < 0.1) {
		return;
	}
	s1 = s2 = 0x12345678;
	Matrix m;
	m.identity();
	Vector3 camPos = g.getCamera()->pos;
	m.translate(camPos);
	g.loadMatrix(&m, true);
	Material mat;
	mat.blend = 0;
	lerpColour(mat.colour, sky->skyColour, Colour::WHITE, dark);
	g.useMaterial(&mat);
	for (int i = 0; i < 8; i++) {
		int size = rnd() & 15;
		GXSetPointSize(size + 4, GX_TO_ZERO);
		float sample = rand() & 0xffff;
		float jitter = sample / 65536.0f;
		float base = 0.001 * jitter;
		drawStars(g, *this, 50, 10000.0f, 8000.0f, base);
	}
	if (dark > 0.9) {
		drawSStar(g);
	}
}

void Stars::drawSStar(Gfx& g)
{
	if (timer == 0) {
		timer = 600;
		float radius = 7000.0f;
		float height = 7000.0f;
		float travelTime = 100.0f;
		float vz;
		float a = (2.0 * PI / 4096.0) * (float)(rand() & 0xfff);
		float s = sinf(a);
		float c = cosf(a);
		pos.x = radius * -s;
		pos.y = height;
		pos.z = radius * c;
		vz = pos.x / travelTime;
		float vy = -10 - (rand() & 7);
		vel.x = pos.z / travelTime;
		vel.y = vy;
		vel.z = vz;
	}
	if (timer > 0) {
		Material m;
		m.blend = 0;
		m.type = 2;
		m.flags |= 1;
		g.useMaterial(&m);
		Colour c1 = Colour::WHITE;
		Colour c2 = c1;
		c2.a = 0;
		timer--;
		g.setCullMode(0);
		g.beginPrim(9, 1, 3);
		float tx, ty, dz;
		float vx = vel.x;
		float vy = vel.y;
		float vz = vel.z;
		float dx = -vx;
		float dy = -vy;
		tx = 50.0f * dx;
		ty = 50.0f * dy;
		dz = -vz;
		float tz = 50.0f * dz;
		float sx = 2.0f * dz;
		float sy = 2.0f * vx;
		float sz = 2.0f * vy;
		char padVertices[64];
		g.primPos(pos.x + tx, pos.y + ty, pos.z + tz);
		g.primClr(c2);
		g.primPos(pos.x + sx, pos.y + sy, pos.z + sz);
		g.primClr(c2);
		g.primPos(pos.x - sx, pos.y - sy, pos.z - sz);
		g.primClr(c1);
		g.endPrim();
		g.setCullMode(2);
		PSVECAdd(&pos, &vel, &pos);
		if (timer < 420) {
			PSVECScale(&vel, &vel, 0.99f);
		}
	}
}

void StarSpiral::update()
{
	phase += 0.001f;
	spin += 0.02;
	map->updateObject(this);
}

static inline float starBrightness(StarSpiral& spiral)
{
	return std::fabs(sinf(spiral.phase));
}

static inline void setStarSize(Stars& stars)
{
	int mask = 31;
	int minSize = 8;
	int size = stars.rnd() & mask;
	unsigned char pointSize = size + minSize;
	GXSetPointSize(pointSize, GX_TO_ZERO);
}

void StarSpiral::draw(Gfx& g)
{
	if (!onScreen(g)) {
		return;
	}
	float f = dist / 15000.0f;
	if (f > 1.0f) {
		return;
	}
	if (f < 0.0f) {
		f = 0.0f;
	}
	float fade = 1.0f - f;
	Matrix m;
	m.identity();
	m.translate(pos);
	g.loadMatrix(&m, true);
	Material mat;
	mat.blend = 6;
	mat.type = 7;
	g.useMaterial(&mat);
	stars.s1 = stars.s2 = 0x12345678;
	ColourRamp r;
	Colour tmp;
	Colour c;
	float t;
	Colour white(255, 255, 255, 255);
	r.add(white);
	Colour tint;
	t = starBrightness(*this);
	tint = ramp.get(t);
	r.add(tint);
	int n = 40.0f * fade;
	for (int i = 0; i < n; i++) {
		float u = (stars.rnd() & 0xffff) / 65536.0f;
		t = (stars.rnd() & 0xffff) / 65536.0f;
		tmp = r.get(t);
		c.r = tmp.r;
		c.g = tmp.g;
		c.b = tmp.b;
		c.a = tmp.a;
		float a = (2.0 * PI / 65536.0) * (float)(stars.rnd() & 0xffff);
		c.a = 150.0f * ((1.0f - u) * (fade * std::fabs(sinf(2.0f * spin + a))));
		g.setColour(c);
		setStarSize(stars);
		float sample = (stars.rnd() & 0xffff) / 65536.0f + 0.2;
		float radius = spiralRadius;
		float rad = radius / 2.0f + (u / 2.0f) * radius;
		drawStars(g, stars, 100, rad, spiralHeight, sample * spin);
	}
}
