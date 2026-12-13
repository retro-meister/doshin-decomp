#include <charPipeline/control.h>
#include <math.h>

void CTRLBuildInverseMatrix(Control *ctrl, Mtx m)
{
	Quaternion quat;
	f32 angle, sine, cosine;
	f32 first, second;
	u8 type = ctrl->type;

	if (type & CTRL_MATRIX) {
		MTXInverse(ctrl->data.matrix, m);
		return;
	}
	if (type & CTRL_QUAT) {
		quat.x = -ctrl->data.transform.orientation.quat.x;
		quat.y = -ctrl->data.transform.orientation.quat.y;
		quat.z = -ctrl->data.transform.orientation.quat.z;
		quat.w = -ctrl->data.transform.orientation.quat.w;
		MTXQuat(m, &quat);
	} else if (type & CTRL_ROTATION) {
		if (ctrl->data.transform.orientation.rotation.z != 0.0f) {
			angle = MTXDegToRad(-ctrl->data.transform.orientation.rotation.x);
			sine = sinf(angle);
			cosine = cosf(angle);
			m[0][0] = cosine;
			m[0][1] = -sine;
			m[0][2] = 0.0f;
			m[0][3] = 0.0f;
			m[1][0] = sine;
			m[1][1] = cosine;
			m[1][2] = 0.0f;
			m[1][3] = 0.0f;
			m[2][0] = 0.0f;
			m[2][1] = 0.0f;
			m[2][2] = 1.0f;
			m[2][3] = 0.0f;
		} else {
			MTXIdentity(m);
		}
		if (ctrl->data.transform.orientation.rotation.y != 0.0f) {
			angle = MTXDegToRad(-ctrl->data.transform.orientation.rotation.y);
			sine = sinf(angle);
			cosine = cosf(angle);
			m[2][0] = m[0][0] * -sine;
			m[2][1] = m[0][1] * -sine;
			m[2][2] = cosine;
			m[0][0] *= cosine;
			m[0][1] *= cosine;
			m[0][2] = sine;
		}
		if (ctrl->data.transform.orientation.rotation.x != 0.0f) {
			angle = MTXDegToRad(-ctrl->data.transform.orientation.rotation.x);
			sine = sinf(angle);
			cosine = cosf(angle);
			m[1][2] = m[2][2] * -sine;
			m[2][2] *= cosine;
			first = m[1][0];
			second = m[2][0];
			m[1][0] = first * cosine - second * sine;
			m[2][0] = m[2][0] * cosine + first * sine;
			first = m[1][1];
			second = m[2][1];
			m[1][1] = first * cosine - second * sine;
			m[2][1] = m[2][1] * cosine + first * sine;
		}
	} else {
		MTXIdentity(m);
	}

	type = ctrl->type;
	if (type & CTRL_TRANSLATION) {
		if ((type & CTRL_QUAT) || (type & CTRL_ROTATION)) {
			m[0][3] = -(m[0][0] * ctrl->data.transform.translation.x + m[0][1] * ctrl->data.transform.translation.y + m[0][2] * ctrl->data.transform.translation.z);
			m[1][3] = -(m[1][0] * ctrl->data.transform.translation.x + m[1][1] * ctrl->data.transform.translation.y + m[1][2] * ctrl->data.transform.translation.z);
			m[2][3] = -(m[2][0] * ctrl->data.transform.translation.x + m[2][1] * ctrl->data.transform.translation.y + m[2][2] * ctrl->data.transform.translation.z);
		} else {
			m[0][3] = -ctrl->data.transform.translation.x;
			m[1][3] = -ctrl->data.transform.translation.y;
			m[2][3] = -ctrl->data.transform.translation.z;
		}
	}
	if (ctrl->type & CTRL_SCALE) {
		quat.x = 1.0f / ctrl->data.transform.scale.x;
		quat.y = 1.0f / ctrl->data.transform.scale.y;
		quat.z = 1.0f / ctrl->data.transform.scale.z;
		m[0][0] *= quat.x;
		m[0][1] *= quat.x;
		m[0][2] *= quat.x;
		m[0][3] *= quat.x;
		m[1][0] *= quat.y;
		m[1][1] *= quat.y;
		m[1][2] *= quat.y;
		m[1][3] *= quat.y;
		m[2][0] *= quat.z;
		m[2][1] *= quat.z;
		m[2][2] *= quat.z;
		m[2][3] *= quat.z;
	}
}

void CTRLBuildMatrix(Control *ctrl, Mtx m)
{
	f32 angle, sine, cosine;
	f32 first, second;
	u8 type = ctrl->type;

	if (type & CTRL_MATRIX) {
		MTXCopy(ctrl->data.matrix, m);
		return;
	}
	if (type & CTRL_QUAT) {
		MTXQuat(m, &ctrl->data.transform.orientation.quat);
	} else if (type & CTRL_ROTATION) {
		if (ctrl->data.transform.orientation.rotation.x != 0.0f) {
			angle = MTXDegToRad(ctrl->data.transform.orientation.rotation.x);
			sine = sinf(angle);
			cosine = cosf(angle);
			m[0][0] = 1.0f;
			m[0][1] = 0.0f;
			m[0][2] = 0.0f;
			m[0][3] = 0.0f;
			m[1][0] = 0.0f;
			m[1][1] = cosine;
			m[1][2] = -sine;
			m[1][3] = 0.0f;
			m[2][0] = 0.0f;
			m[2][1] = sine;
			m[2][2] = cosine;
			m[2][3] = 0.0f;
		} else {
			MTXIdentity(m);
		}
		if (ctrl->data.transform.orientation.rotation.y != 0.0f) {
			angle = MTXDegToRad(ctrl->data.transform.orientation.rotation.y);
			sine = sinf(angle);
			cosine = cosf(angle);
			m[0][0] = cosine;
			m[0][1] = m[2][1] * sine;
			m[0][2] = m[2][2] * sine;
			m[2][0] = -sine;
			m[2][1] *= cosine;
			m[2][2] *= cosine;
		}
		if (ctrl->data.transform.orientation.rotation.z != 0.0f) {
			angle = MTXDegToRad(ctrl->data.transform.orientation.rotation.z);
			sine = sinf(angle);
			cosine = cosf(angle);
			m[1][0] = m[0][0] * sine;
			m[0][0] *= cosine;
			first = m[0][1];
			second = m[1][1];
			m[1][1] = first * sine + second * cosine;
			m[0][1] = m[0][1] * cosine - second * sine;
			first = m[0][2];
			second = m[1][2];
			m[1][2] = first * sine + second * cosine;
			m[0][2] = m[0][2] * cosine - second * sine;
		}
	} else {
		MTXIdentity(m);
	}
	if (ctrl->type & CTRL_SCALE) {
		m[0][0] *= ctrl->data.transform.scale.x;
		m[1][0] *= ctrl->data.transform.scale.x;
		m[2][0] *= ctrl->data.transform.scale.x;
		m[0][1] *= ctrl->data.transform.scale.y;
		m[1][1] *= ctrl->data.transform.scale.y;
		m[2][1] *= ctrl->data.transform.scale.y;
		m[0][2] *= ctrl->data.transform.scale.z;
		m[1][2] *= ctrl->data.transform.scale.z;
		m[2][2] *= ctrl->data.transform.scale.z;
	}
	if (ctrl->type & CTRL_TRANSLATION) {
		m[0][3] = ctrl->data.transform.translation.x;
		m[1][3] = ctrl->data.transform.translation.y;
		m[2][3] = ctrl->data.transform.translation.z;
	}
}

void CTRLGetTranslation(Control *ctrl, f32 *x, f32 *y, f32 *z)
{
	*x = ctrl->data.transform.translation.x;
	*y = ctrl->data.transform.translation.y;
	*z = ctrl->data.transform.translation.z;
}

void CTRLGetQuat(Control *ctrl, f32 *x, f32 *y, f32 *z, f32 *w)
{
	*x = ctrl->data.transform.orientation.quat.x;
	*y = ctrl->data.transform.orientation.quat.y;
	*z = ctrl->data.transform.orientation.quat.z;
	*w = ctrl->data.transform.orientation.quat.w;
}

void CTRLGetRotation(Control *ctrl, f32 *x, f32 *y, f32 *z)
{
	*x = ctrl->data.transform.orientation.rotation.x;
	*y = ctrl->data.transform.orientation.rotation.y;
	*z = ctrl->data.transform.orientation.rotation.z;
}

void CTRLGetScale(Control *ctrl, f32 *x, f32 *y, f32 *z)
{
	*x = ctrl->data.transform.scale.x;
	*y = ctrl->data.transform.scale.y;
	*z = ctrl->data.transform.scale.z;
}

void CTRLSetMatrix(Control *ctrl, Mtx matrix)
{
	ctrl->type = CTRL_MATRIX;
	MTXCopy(matrix, ctrl->data.matrix);
}

void CTRLSetTranslation(Control *ctrl, f32 x, f32 y, f32 z)
{
	ctrl->type |= CTRL_TRANSLATION;
	ctrl->type &= ~CTRL_MATRIX;
	ctrl->data.transform.translation.x = x;
	ctrl->data.transform.translation.y = y;
	ctrl->data.transform.translation.z = z;
}

void CTRLSetQuat(Control *ctrl, f32 x, f32 y, f32 z, f32 w)
{
	ctrl->type |= CTRL_QUAT;
	ctrl->type &= ~CTRL_ROTATION;
	ctrl->type &= ~CTRL_MATRIX;
	ctrl->data.transform.orientation.quat.x = x;
	ctrl->data.transform.orientation.quat.y = y;
	ctrl->data.transform.orientation.quat.z = z;
	ctrl->data.transform.orientation.quat.w = w;
}

void CTRLSetRotation(Control *ctrl, f32 x, f32 y, f32 z)
{
	ctrl->type |= CTRL_ROTATION;
	ctrl->type &= ~CTRL_QUAT;
	ctrl->type &= ~CTRL_MATRIX;
	ctrl->data.transform.orientation.rotation.x = x;
	ctrl->data.transform.orientation.rotation.y = y;
	ctrl->data.transform.orientation.rotation.z = z;
}

void CTRLSetScale(Control *ctrl, f32 x, f32 y, f32 z)
{
	ctrl->type |= CTRL_SCALE;
	ctrl->type &= ~CTRL_MATRIX;
	ctrl->data.transform.scale.x = x;
	ctrl->data.transform.scale.y = y;
	ctrl->data.transform.scale.z = z;
}
