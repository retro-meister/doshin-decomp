#include <charPipeline/anim.h>
#include <math.h>

#pragma force_active on
static void Slerp(Quaternion *first, Quaternion *second, Quaternion *result, f32 t)
{
	f32 cosine, a, b, angle, invSine;
	const f32 epsilon = 0.000001f;
	const f32 halfPi = 1.57079632679f;

	cosine = first->x * second->x + first->y * second->y
	         + first->z * second->z + first->w * second->w;
	if (1.0f + cosine > epsilon) {
		if (1.0f - cosine > epsilon) {
			angle = acosf(cosine);
			t *= angle;
			invSine = 1.0f / sinf(angle);
			a = invSine * sinf(angle - t);
			b = invSine * sinf(t);
		} else {
			a = 1.0f - t;
			b = t;
		}
		result->x = a * first->x + b * second->x;
		result->y = a * first->y + b * second->y;
		result->z = a * first->z + b * second->z;
		result->w = a * first->w + b * second->w;
	} else {
		result->x = -second->y;
		result->y = second->x;
		result->z = -second->w;
		result->w = second->z;
		t *= halfPi;
		a = sinf(halfPi - t);
		b = sinf(t);
		result->x = a * first->x + b * result->x;
		result->y = a * first->y + b * result->y;
		result->z = a * first->z + b * result->z;
		result->w = a * first->w + b * result->w;
	}
}

static f32 Ease(f32 t, f32 easeIn, f32 easeOut)
{
	f32 sum = easeIn + easeOut;
	f32 scale;

	if (t == 0.0f || t == 1.0f || sum == 0.0f) {
		return t;
	}
	if (sum > 1.0f) {
		scale = 1.0f / sum;
		easeIn *= scale;
		easeOut *= scale;
		scale = 0.5f - scale;
	} else {
		scale = 0.5f - 1.0f / sum;
	}
	if (t < easeIn) {
		return t * (t * (scale / easeIn));
	}
	if (t < 1.0f - easeOut) {
		return scale * (2.0f * t - easeIn);
	}
	t = 1.0f - t;
	return 1.0f - t * (t * (scale / easeOut));
}
#pragma force_active reset

void ANIMSetSpeed(ANIMState *state, f32 speed)
{
	if (state != NULL) {
		state->speed = speed;
	}
}

void ANIMSetTime(ANIMState *state, f32 time)
{
	if (state != NULL) {
		state->time = time;
		if (state->time > state->track->duration) {
			state->time = state->track->duration;
		}
	}
}

void ANIMBind(ANIMState *state, Control *control, ANIMTrack *track, f32 time)
{
	if (track != NULL) {
		control->type = 0;
		state->control = control;
		state->track = track;
		state->time = time;
		state->loop = track->loop;
	}
}
