#ifndef KYOJIN_CHART_HPP
#define KYOJIN_CHART_HPP

#include <math.h>
#include <stdio.h>
#include "Kyojin/gamemode.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/material.hpp"
#include "Kyojin/options.hpp"
#include "Kyojin/texture.hpp"

class Colour;
class Stats;

class ChartGameMode : public BasicGameMode {
public:
	struct Point {
		float x;
		float y;
	};

	struct Card {
		void drawBack(Gfx& gfx);
		void drawFront(Gfx& gfx, Texture* tileTex, Texture* bgTex);
		void load(Gfx& gfx, int d)
		{
			if (d >= 0 && d <= 49) {
				day = d;
				if (day != loadedDay) {
					if (!tex) {
						tex = gfx.createTexture();
					} else {
						tex->syncLoad();
						tex->free();
					}
					Path path;
					sprintf(path.str, "/doshin/textures/card/card%03d.tpl", day + 1);
					tex->loadASync(path.str);
					loadedDay = day;
				}
			}
		}

		int day;
		int loadedDay;
		float rot;
		Texture* tex;
	};

	virtual bool init(int);
	virtual void initGfx(Gfx& gfx);
	virtual void draw(Gfx& gfx);

	void drawGraph(Gfx& gfx, Stats* st, Colour& col);
	void drawChart(Gfx& gfx);
	void drawDayList(Gfx& gfx);
	void setRot(Gfx& gfx, float rot);

	static void polar(float r, float angle, float& x, float& y)
	{
		x = r * -std::sin(angle);
		y = r * std::cos(angle);
	}
	void calcPos(float r, float angle, Point& p)
	{
		float x, y;
		polar(r, angle, x, y);
		y *= 0.8;
		x += chartX;
		y = chartY - y;
		p.x = x;
		p.y = y;
	}
	Point calcPos(float r, float angle)
	{
		Point p;
		calcPos(r, angle, p);
		return p;
	}
	void drawCenter(Gfx& gfx)
	{
		Point center;
		center.x = chartX;
		center.y = chartY;
		gfx.primPos(center.x, center.y, 0.0f);
	}
	void drawLabels(Gfx& gfx)
	{
		drawLabel(gfx, 0.0f, 2);
		drawLabel(gfx, 1.2566371f, 3);
		drawLabel(gfx, 2.5132742f, 4);
		drawLabel(gfx, 3.7699113f, 5);
		drawLabel(gfx, 5.0265484f, 6);
	}
	void drawLabel(Gfx& gfx, float angle, int tileId)
	{
		Point p;
		float radius = 150.0f;
		calcPos(radius, angle, p);
		float x = p.x;
		float y = p.y;
		Texture::Tile* t = tileTex->findTile(tileId);
		int width = t->getWidth();
		x -= width / 2;
		tileTex->drawTile(gfx, t, (int)x, (int)y, 1.0f, 1.0f);
	}
	void drawCard(Gfx& gfx, int idx)
	{
		if (cards[idx].day >= 0 && cards[idx].day <= 49) {
			setRot(gfx, cards[idx].rot);
			gfx.setCullMode(1);
			cards[idx].drawBack(gfx);
			gfx.setCullMode(2);
			cards[idx].drawFront(gfx, tileTex, cardBgTex);
		}
	}
	void drawChartManual(Gfx& gfx)
	{
		Material mat;
#ifdef VERSION_PAL
		mat.blend = 0;
#endif
		mat.mode = 2;
		mat.addTexture(chartManualTex, 0);
		gfx.useMaterial(&mat);
		chartManualTex->drawCenter(gfx, 320, 425);
	}
	void drawCardManual(Gfx& gfx)
	{
		Material mat;
#ifdef VERSION_PAL
		mat.blend = 0;
#endif
		mat.mode = 2;
		mat.addTexture(cardManualTex, 0);
		gfx.useMaterial(&mat);
		cardManualTex->drawCenter(gfx, 320, 425);
	}

	Texture* bgTex;
	Texture* tileTex;
	Texture* cardBgTex;
	Texture* chartManualTex;
	Texture* cardManualTex;
	int curDay;
	int scrollDay;
	int maxDay;
	char dayEnabled[50];
	int chartX;
	int chartY;
	int mode;
	Card cards[4];
};

#endif
