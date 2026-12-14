#include "Kyojin/shapes.hpp"
#include "Kyojin/shape.hpp"
#include "Kyojin/gfx.hpp"
#include "Kyojin/sys.hpp"
#include "Kyojin/txtstream.hpp"

ShapeMgr shpMgr;

static inline char* findDir(unsigned int id)
{
	for (ShapeDir* d = dirs; d->id; d++) {
		if (d->id == id) {
			return d->name;
		}
	}
	return "/";
}

inline ShapeFile* ShapeMgr::findFile(unsigned int id)
{
	for (ShapeFile* f = files; f->id; f++) {
		if (f->id == id) {
			return f;
		}
	}
	return 0;
}


void ShapeMgr::init()
{
	for (ShapeFile* f = files; f->id; f++) {
		f->shape = 0;
	}
	cur = files;
}

void ShapeMgr::preLoad()
{
	for (ShapeFile* f = files; f->id; f++) {
		if (f->flags & 0x10) {
			getShape(f->id)->syncLoad();
		}
	}
}

void ShapeMgr::releaseShape(Shape* shape)
{
	if (shape->refs == 0) {
		sys->getLog(1)->printf("Shape already released\n");
	}
	if (shape->refs > 0) {
		shape->refs--;
	}
}

Shape* ShapeMgr::getShape(unsigned int id)
{
	Gfx& gfx = sys->getGfx();
	ShapeFile* f = findFile(id);
	if (f) {
		if (!f->shape) {
			Shape* s;
			if (f->flags & 1) {
				if (f->animFrom) {
					s = gfx.loadShape(findDir(f->dir), f->name, 0);
					Shape* anim = getShape(f->animFrom);
					s->useAnimFrom(anim);
				} else {
					s = gfx.loadShape(findDir(f->dir), f->name, f->name);
				}
			} else {
				s = gfx.loadShape(findDir(f->dir), f->name, 0);
			}
			f->shape = s;
			if (f->flags & 4) {
				f->shape->setFlag1();
			}
			if (f->flags & 8) {
				f->shape->setFlag2();
			}
		}
		if (f->shape && f->shape->isShared()) {
			f->shape->refs++;
		}
		return f->shape;
	}
	return 0;
}

void ShapeMgr::update()
{
	Gfx& gfx = sys->getGfx();
	ShapeFile* f = cur;
	if (f->id) {
		if (!(f->flags & 0x10) && f->shape && f->shape->refs == 0 && f->shape->checkLoad()) {
			gfx.unloadShape(f->shape);
			delete f->shape;
			f->shape = 0;
		}
		cur++;
	} else {
		cur = files;
	}
	for (ShapeFile* t = files; t->id; t++) {
		if (!(t->flags & 2)) {
			break;
		}
		if (t->shape && t->shape->checkLoad()) {
			t->shape->doTick();
		}
	}
}

ShapeDir dirs[31] = {
	{ '/dos', "/doshin/shapes/dos" },
	{ '/hou', "/doshin/shapes/hou" },
	{ '/man', "/doshin/shapes/man" },
	{ '/fla', "/doshin/shapes/fla" },
	{ '/clo', "/doshin/shapes/clo" },
	{ '/eff', "/doshin/shapes/eff" },
	{ '/mar', "/doshin/shapes/mar" },
	{ '/tem', "/doshin/shapes/tem" },
	{ '/mem', "/doshin/shapes/mem" },
	{ '/fie', "/doshin/shapes/fie" },
	{ '/mil', "/doshin/shapes/mil" },
	{ '/tol', "/doshin/shapes/tol" },
	{ '/man', "/doshin/shapes/man" },
	{ '/con', "/doshin/shapes/con_" },
	{ '/gun', "/doshin/shapes/gun" },
	{ '/wal', "/doshin/shapes/wal" },
	{ '/far', "/doshin/shapes/far" },
	{ '/tow', "/doshin/shapes/tow" },
	{ '/par', "/doshin/shapes/par" },
	{ '/flo', "/doshin/shapes/flo" },
	{ '/bil', "/doshin/shapes/bil" },
	{ '/fil', "/doshin/shapes/fil" },
	{ '/bre', "/doshin/shapes/bre" },
	{ '/box', "/doshin/shapes/box" },
	{ '/nou', "/doshin/shapes/nou10" },
	{ '/dis', "/doshin/shapes/dis" },
	{ '/tre', "/doshin/shapes/tre" },
	{ '/fis', "/doshin/shapes/fish" },
	{ '/anl', "/doshin/shapes/anml" },
	{ '/snl', "/doshin/shapes/spanml" },
	{ 0, 0 },
};

ShapeFile files[] = {
	{ 3, 'mil1', '/mil', "mil10", 0, 0 },
	{ 3, 'mil2', '/mil', "mil20", 0, 0 },
	{ 23, 'fla1', '/fla', "fla10", 0, 0 },
	{ 23, 'fla2', '/fla', "fla20", 'fla1', 0 },
	{ 23, 'fla3', '/fla', "fla30", 'fla1', 0 },
	{ 23, 'fla4', '/fla', "fla40", 'fla1', 0 },
	{ 3, 'disT', '/dis', "dis20", 0, 0 },
	{ 17, 'dos1', '/dos', "dos10", 0, 0 },
	{ 17, 'dos2', '/dos', "dos20", 0, 0 },
	{ 4, 'bil1', '/bil', "bil10", 0, 0 },
	{ 4, 'bil2', '/bil', "bil11", 0, 0 },
	{ 4, 'bil3', '/bil', "bil12", 0, 0 },
	{ 4, 'bil4', '/bil', "bil40", 0, 0 },
	{ 4, 'bil5', '/bil', "bil41", 0, 0 },
	{ 4, 'bil6', '/bil', "bil42", 0, 0 },
	{ 4, 'bil7', '/bil', "bil42", 0, 0 },
	{ 4, 'bil8', '/bil', "bil50", 0, 0 },
	{ 4, 'bil9', '/bil', "bil51", 0, 0 },
	{ 4, 'bilA', '/bil', "bil52", 0, 0 },
	{ 4, 'bilB', '/bil', "bil52", 0, 0 },
	{ 0, 'par1', '/par', "par10", 0, 0 },
	{ 4, 'flo1', '/flo', "flo10", 0, 0 },
	{ 4, 'flo2', '/flo', "flo20", 0, 0 },
	{ 4, 'flo3', '/flo', "flo30", 0, 0 },
	{ 4, 'flo4', '/flo', "flo60", 0, 0 },
	{ 0, 'tow1', '/tow', "tow10", 0, 0 },
	{ 0, 'tow2', '/tow', "tow20", 0, 0 },
	{ 0, 'hou0', '/hou', "hou10", 0, 0 },
	{ 0, 'hou1', '/hou', "hou11", 0, 0 },
	{ 0, 'hou2', '/hou', "hou12", 0, 0 },
	{ 0, 'hou3', '/hou', "hou13", 0, 0 },
	{ 4, 'hou4', '/hou', "hou14", 0, 0 },
	{ 4, 'hou5', '/hou', "hou15", 0, 0 },
	{ 4, 'hou6', '/hou', "hou16", 0, 0 },
	{ 4, 'hou7', '/hou', "hou17", 0, 0 },
	{ 17, 'bre0', '/bre', "bre02", 0, 0 },
	{ 17, 'bre1', '/bre', "bre04", 0, 0 },
	{ 5, 'tre1', '/tre', "tre01101", 0, 0 },
	{ 5, 'tre2', '/tre', "tre01301", 0, 0 },
	{ 5, 'tre3', '/tre', "tre01701", 0, 0 },
	{ 5, 'tre4', '/tre', "tre019", 0, 0 },
	{ 5, 'tr21', '/tre', "tre02101", 0, 0 },
	{ 5, 'tr22', '/tre', "tre02301", 0, 0 },
	{ 5, 'tr23', '/tre', "tre02701", 0, 0 },
	{ 5, 'tr24', '/tre', "tre029", 0, 0 },
	{ 5, 'tr31', '/tre', "tre03101", 0, 0 },
	{ 5, 'tr32', '/tre', "tre03301", 0, 0 },
	{ 5, 'tr33', '/tre', "tre03701", 0, 0 },
	{ 5, 'tr34', '/tre', "tre039", 0, 0 },
	{ 5, 'tr41', '/tre', "tre04101", 0, 0 },
	{ 5, 'tr42', '/tre', "tre04301", 0, 0 },
	{ 5, 'tr43', '/tre', "tre04701", 0, 0 },
	{ 5, 'tr44', '/tre', "tre049", 0, 0 },
	{ 4, 'tre5', '/tre', "tre012", 0, 0 },
	{ 4, 'tre6', '/tre', "tre014", 0, 0 },
	{ 4, 'tre7', '/tre', "tre016", 0, 0 },
	{ 4, 'tre8', '/tre', "tre018", 0, 0 },
	{ 4, 'tr25', '/tre', "tre022", 0, 0 },
	{ 4, 'tr26', '/tre', "tre024", 0, 0 },
	{ 4, 'tr27', '/tre', "tre026", 0, 0 },
	{ 4, 'tr28', '/tre', "tre028", 0, 0 },
	{ 4, 'tr35', '/tre', "tre032", 0, 0 },
	{ 4, 'tr36', '/tre', "tre034", 0, 0 },
	{ 4, 'tr37', '/tre', "tre036", 0, 0 },
	{ 4, 'tr38', '/tre', "tre038", 0, 0 },
	{ 4, 'tr45', '/tre', "tre042", 0, 0 },
	{ 4, 'tr46', '/tre', "tre044", 0, 0 },
	{ 4, 'tr47', '/tre', "tre046", 0, 0 },
	{ 4, 'tr48', '/tre', "tre048", 0, 0 },
	{ 0, 'mar1', '/mar', "mar10", 0, 0 },
	{ 0, 'mar2', '/mar', "mar20", 0, 0 },
	{ 0, 'mar3', '/mar', "mar30", 0, 0 },
	{ 0, 'mar4', '/mar', "mar40", 0, 0 },
	{ 0, 'tem1', '/tem', "tem10", 0, 0 },
	{ 0, 'tem2', '/tem', "tem20", 0, 0 },
	{ 0, 'tem3', '/tem', "tem30", 0, 0 },
	{ 0, 'tem4', '/tem', "tem40", 0, 0 },
	{ 0, 'gun1', '/gun', "gun10", 0, 0 },
	{ 0, 'gun2', '/gun', "gun20", 0, 0 },
	{ 4, 'fil1', '/fil', "fil50", 0, 0 },
	{ 4, 'fil2', '/fil', "fil51", 0, 0 },
	{ 4, 'fil3', '/fil', "fil50", 0, 0 },
	{ 4, 'fil4', '/fil', "fil51", 0, 0 },
	{ 4, 'far1', '/far', "far10", 0, 0 },
	{ 4, 'far2', '/far', "far20", 0, 0 },
	{ 4, 'fie1', '/fie', "fie10", 0, 0 },
	{ 4, 'fie2', '/fie', "fie11", 0, 0 },
	{ 4, 'fie3', '/fie', "fie20", 0, 0 },
	{ 4, 'fie4', '/fie', "fie21", 0, 0 },
	{ 4, 'fie5', '/fie', "fie30", 0, 0 },
	{ 4, 'fie6', '/fie', "fie31", 0, 0 },
	{ 4, 'fie7', '/fie', "fie40", 0, 0 },
	{ 4, 'fie8', '/fie', "fie41", 0, 0 },
	{ 0, 'clo1', '/clo', "clo10", 0, 0 },
	{ 0, 'clo2', '/clo', "clo20", 0, 0 },
	{ 0, 'clo3', '/clo', "clo30", 0, 0 },
	{ 0, 'clo4', '/clo', "clo40", 0, 0 },
	{ 0, 'clo5', '/clo', "clo50", 0, 0 },
	{ 17, 'manr', '/man', "manr", 0, 0 },
	{ 17, 'womr', '/man', "womanr", 'manr', 0 },
	{ 17, 'womg', '/man', "womang", 'manr', 0 },
	{ 17, 'womb', '/man', "womanb", 'manr', 0 },
	{ 17, 'womy', '/man', "womany", 'manr', 0 },
	{ 17, 'mang', '/man', "mang", 'manr', 0 },
	{ 17, 'manb', '/man', "manb", 'manr', 0 },
	{ 17, 'many', '/man', "many", 'manr', 0 },
	{ 17, 'manf', '/man', "ufor", 'manr', 0 },
	{ 17, 'womf', '/man', "ufor", 'manr', 0 },
	{ 0, 'wal1', '/wal', "wal10", 0, 0 },
	{ 0, 'wal2', '/wal', "wal20", 0, 0 },
	{ 0, 'wal3', '/wal', "wal30", 0, 0 },
	{ 4, 'wal4', '/flo', "flo10", 0, 0 },
	{ 1, 'e005', '/eff', "e005", 0, 0 },
	{ 1, 'e006', '/eff', "e006", 0, 0 },
	{ 1, 'e009', '/eff', "e009", 0, 0 },
	{ 1, 'e064', '/eff', "e064", 0, 0 },
	{ 4, 'e070', '/eff', "e070", 0, 0 },
	{ 17, 'e001', '/eff', "e001", 0, 0 },
	{ 17, 'e002', '/eff', "e002", 0, 0 },
	{ 17, 'e004', '/eff', "e004", 0, 0 },
	{ 17, 'e013', '/eff', "e013", 0, 0 },
	{ 17, 'e016', '/eff', "e016", 0, 0 },
	{ 5, 'e067', '/eff', "e067", 0, 0 },
	{ 21, 'e065', '/eff', "e065", 0, 0 },
	{ 17, 'bird', '/eff', "e036", 0, 0 },
#ifdef VERSION_PAL
	{ 21, 'fis0', '/fis', "fish00", 0, 0 },
#endif
	{ 17, 'fis1', '/fis', "fish01", 0, 0 },
	{ 17, 'fis2', '/fis', "fish02", 0, 0 },
	{ 17, 'fis3', '/fis', "fish03", 0, 0 },
	{ 17, 'fis4', '/fis', "fish04", 0, 0 },
	{ 17, 'fis5', '/fis', "fish05", 0, 0 },
#ifdef VERSION_PAL
	{ 21, 'fis6', '/fis', "fish06", 0, 0 },
#else
	{ 17, 'fis6', '/fis', "fish06", 0, 0 },
#endif
	{ 17, 'fis7', '/fis', "fish07", 0, 0 },
	{ 1, 'anm1', '/fil', "cow00", 0, 0 },
	{ 1, 'anm2', '/fil', "hos00", 0, 0 },
	{ 1, 'anm3', '/anl', "anml01", 0, 0 },
	{ 5, 'anm4', '/anl', "anml02", 0, 0 },
	{ 1, 'anm5', '/anl', "anml03", 0, 0 },
	{ 5, 'anm6', '/snl', "spanml01", 0, 0 },
	{ 1, 'anm7', '/snl', "spanml04", 0, 0 },
	{ 5, 'anm8', '/snl', "spanml03", 0, 0 },
	{ 1, 'anm9', '/snl', "spanml02", 0, 0 },
	{ 0, 'tol1', '/tol', "tool002", 0, 0 },
	{ 0, 'tol2', '/tol', "tool004", 0, 0 },
	{ 0, 'meat', '/tol', "tool010", 0, 0 },
	{ 0, 'ball', '/tol', "tool014", 0, 0 },
	{ 4, 'hula', '/tol', "tool013", 0, 0 },
	{ 0, 'spos', '/mem', "mem13", 0, 0 },
	{ 4, 'mem0', '/mem', "mem20", 0, 0 },
	{ 4, 'mem1', '/mem', "mem21", 0, 0 },
	{ 4, 'mem2', '/mem', "mem22", 0, 0 },
	{ 4, 'mem3', '/mem', "mem23", 0, 0 },
	{ 4, 'mem4', '/mem', "mem24", 0, 0 },
	{ 4, 'mem5', '/mem', "mem25", 0, 0 },
	{ 4, 'mem6', '/mem', "mem26", 0, 0 },
	{ 4, 'mem7', '/mem', "mem27", 0, 0 },
	{ 4, 'mem8', '/mem', "mem28", 0, 0 },
	{ 4, 'mem9', '/mem', "mem29", 0, 0 },
	{ 4, 'memA', '/mem', "mem30", 0, 0 },
	{ 4, 'memB', '/mem', "mem31", 0, 0 },
	{ 4, 'memC', '/mem', "mem32", 0, 0 },
	{ 4, 'memD', '/mem', "mem33", 0, 0 },
	{ 4, 'memE', '/mem', "mem34", 0, 0 },
	{ 4, 'memF', '/mem', "mem35", 0, 0 },
	{ 4, 'memS', '/mem', "mem36", 0, 0 },
	{ 4, 'memR', '/mem', "mem61", 0, 0 },
	{ 4, 'laun', '/mem', "mem60", 0, 0 },
	{ 4, 'Mem0', '/mem', "mem20", 0, 0 },
	{ 4, 'Mem1', '/mem', "mem41", 0, 0 },
	{ 4, 'Mem2', '/mem', "mem42", 0, 0 },
	{ 4, 'Mem3', '/mem', "mem43", 0, 0 },
	{ 4, 'Mem4', '/mem', "mem44", 0, 0 },
	{ 4, 'Mem5', '/mem', "mem45", 0, 0 },
	{ 4, 'Mem6', '/mem', "mem46", 0, 0 },
	{ 4, 'Mem7', '/mem', "mem47", 0, 0 },
	{ 4, 'Mem8', '/mem', "mem48", 0, 0 },
	{ 4, 'Mem9', '/mem', "mem49", 0, 0 },
	{ 4, 'MemA', '/mem', "mem50", 0, 0 },
	{ 4, 'MemB', '/mem', "mem51", 0, 0 },
	{ 4, 'MemC', '/mem', "mem52", 0, 0 },
	{ 4, 'MemD', '/mem', "mem53", 0, 0 },
	{ 4, 'MemE', '/mem', "mem54", 0, 0 },
	{ 4, 'MemF', '/mem', "mem55", 0, 0 },
	{ 4, 'MemS', '/mem', "mem36", 0, 0 },
	{ 4, 'MemR', '/mem', "mem61", 0, 0 },
	{ 4, 'con1', '/con', "con10", 0, 0 },
	{ 4, 'con2', '/con', "con11", 0, 0 },
	{ 4, 'con3', '/con', "con12", 0, 0 },
	{ 4, 'con4', '/con', "con13", 0, 0 },
	{ 4, 'con5', '/con', "con30", 0, 0 },
	{ 4, 'con6', '/con', "con31", 0, 0 },
	{ 4, 'con7', '/con', "con32", 0, 0 },
	{ 4, 'con8', '/con', "con33", 0, 0 },
	{ 4, 'con9', '/con', "con50", 0, 0 },
	{ 4, 'conA', '/con', "con51", 0, 0 },
	{ 4, 'conB', '/con', "con52", 0, 0 },
	{ 4, 'conC', '/con', "con53", 0, 0 },
	{ 4, 'conB', '/con', "con50", 0, 0 },
	{ 4, 'conC', '/con', "con51", 0, 0 },
	{ 4, 'conD', '/con', "con52", 0, 0 },
	{ 4, 'conE', '/con', "con53", 0, 0 },
	{ 4, 'conF', '/con', "con60", 0, 0 },
	{ 4, 'conG', '/con', "con61", 0, 0 },
	{ 4, 'conH', '/con', "con62", 0, 0 },
	{ 4, 'conI', '/con', "con63", 0, 0 },
	{ 4, 'conJ', '/con', "con71", 0, 0 },
	{ 4, 'conK', '/con', "con71", 0, 0 },
	{ 4, 'conL', '/con', "con72", 0, 0 },
	{ 4, 'conM', '/con', "con73", 0, 0 },
#ifdef VERSION_PAL
	{ 16, 'boxS', '/box', "box01", 0, 0 },
	{ 16, 'box1', '/box', "box01", 0, 0 },
	{ 16, 'box2', '/box', "box02", 0, 0 },
	{ 16, 'box3', '/box', "box03", 0, 0 },
	{ 16, 'box4', '/box', "box04", 0, 0 },
	{ 16, 'box5', '/box', "box05", 0, 0 },
#else
	{ 0, 'boxS', '/box', "box01", 0, 0 },
	{ 0, 'box1', '/box', "box01", 0, 0 },
	{ 0, 'box2', '/box', "box02", 0, 0 },
	{ 0, 'box3', '/box', "box03", 0, 0 },
	{ 0, 'box4', '/box', "box04", 0, 0 },
	{ 0, 'box5', '/box', "box05", 0, 0 },
#endif
	{ 1, 'nou1', '/nou', "nou10001", 0, 0 },
	{ 1, 'nou2', '/nou', "nou10001", 0, 0 },
	{ 9, 'rain', '/dis', "dis30", 0, 0 },
	{ 0, 'rok1', '/dis', "dis50", 0, 0 },
	{ 1, 'rok2', '/dis', "dis51", 0, 0 },
	{ 0, 0, 0, 0, 0, 0 },
};

