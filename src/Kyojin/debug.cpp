#include <stdio.h>
#include "Kyojin/debug.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/material.hpp"

Debug debug;

void Debug::reset()
{
	numLines = 0;
	enabled = true;
}

void Debug::draw(Gfx& gfx, float x, float y)
{
	gfx.useMaterial(gfx.material);
	for (int i = 0; i < numLines; i++) {
		gfx.drawString(lines[i], x, y);
		y += 16.0f;
	}
	numLines = 0;
	enabled = true;
}

void TimerView::draw(Gfx& gfx, int mask)
{
	float x = 80.0f;
	float top = 350.0f;
	float width = 500.0f;
	float y = top;
	Material mat;
	char buf[32];

	mat.init();
	mat.type = 2;
	mat.blend = 0;

	float max = 0.0f;
	for (int i = 0; i < 32; i++) {
		if (mask & (1 << i)) {
			if (times[i] > max) {
				max = times[i];
			}
		}
	}

	float scale = width;
	if (max > 1.0f) {
		scale = width / (int)(max + 1.0f);
	}

	for (int i = 0; i < 32; i++) {
		if (mask & (1 << i)) {
			float t = times[i];
			sprintf(buf, "%1.2f", t);
			mat.colour = colours[i];
			mat.colour.a = 200;
			gfx.useMaterial(&mat);
			gfx.drawRectangle(x, y, scale * t, 10.0f);
			gfx.useMaterial(gfx.material);
			gfx.drawString(buf, x - 70.0f, y);
			if (names[i]) {
				gfx.drawString(names[i], x + width + 5.0f, y);
			}
			y += 15.0f;
		}
	}

	for (int i = 0; i < (int)(max + 1.0f); i++) {
		mat.colour = Colour::RED;
		mat.colour.a = 36;
		gfx.useMaterial(&mat);
		gfx.drawRectangle(x, top, scale, y - top - 1.0f);
		mat.colour.a = 255;
		gfx.useMaterial(&mat);
		gfx.drawFrame(x, top, scale, y - top - 1.0f);
		x += scale + 1.0f;
	}
}

EditValue::EditValue(char* n, int* p, int s, int mn, int mx)
{
	name = n;
	ptr.i = p;
	step.i = s;
	min.i = mn;
	max.i = mx;
	type = 1;
}

void EditValue::inc()
{
	switch (type) {
	case 0:
		*ptr.f += step.f;
		if (*ptr.f > max.f) {
			*ptr.f = max.f;
		}
		break;
	case 1:
		*ptr.i += step.i;
		if (*ptr.i > max.i) {
			*ptr.i = max.i;
		}
		break;
	}
}

void EditValue::dec()
{
	switch (type) {
	case 0:
		*ptr.f -= step.f;
		if (*ptr.f < min.f) {
			*ptr.f = min.f;
		}
		break;
	case 1:
		*ptr.i -= step.i;
		if (*ptr.i < min.i) {
			*ptr.i = min.i;
		}
		break;
	}
}

void EditValue::toString(char* buf)
{
	switch (type) {
	case 0:
		sprintf(buf, "%s: %8.2f", name, *ptr.f);
		break;
	case 1:
		sprintf(buf, "%s: %d", name, *ptr.i);
		break;
	}
}
