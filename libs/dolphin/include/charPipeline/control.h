#ifndef _CHARPIPELINE_CONTROL_H_
#define _CHARPIPELINE_CONTROL_H_

#include <dolphin/mtx.h>

enum {
	CTRL_SCALE = 1,
	CTRL_ROTATION = 2,
	CTRL_QUAT = 4,
	CTRL_TRANSLATION = 8,
	CTRL_MATRIX = 16,
};

typedef struct {
	u8 type;
	union {
		Mtx matrix;
		struct {
			Vec scale;
			union {
				Vec rotation;
				Quaternion quat;
			} orientation;
			Vec translation;
		} transform;
	} data;
} Control;

void CTRLBuildInverseMatrix(Control *ctrl, Mtx matrix);
void CTRLBuildMatrix(Control *ctrl, Mtx matrix);
void CTRLGetTranslation(Control *ctrl, f32 *x, f32 *y, f32 *z);
void CTRLGetQuat(Control *ctrl, f32 *x, f32 *y, f32 *z, f32 *w);
void CTRLGetRotation(Control *ctrl, f32 *x, f32 *y, f32 *z);
void CTRLGetScale(Control *ctrl, f32 *x, f32 *y, f32 *z);
void CTRLSetMatrix(Control *ctrl, Mtx matrix);
void CTRLSetTranslation(Control *ctrl, f32 x, f32 y, f32 z);
void CTRLSetQuat(Control *ctrl, f32 x, f32 y, f32 z, f32 w);
void CTRLSetRotation(Control *ctrl, f32 x, f32 y, f32 z);
void CTRLSetScale(Control *ctrl, f32 x, f32 y, f32 z);

#endif
