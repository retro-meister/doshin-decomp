#include <charPipeline/anim.h>
#include <charPipeline/file.h>
#include <math.h>

static f32 QuatShift = 1.0f / 16384.0f;
static f32 EaseShift = 1.0f / 16384.0f;
static u8 QuatType = 3;
static u8 EaseType = 3;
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
static void GetData(u8 type, const void *encoded, f32 *data, u8 count, f32 scale)
{
	u8 i;

	switch (type) {
	case 0:
		for (i = 0; i < count; ++i) {
			data[i] = scale * ((const u8 *)encoded)[i];
		}
		break;
	case 1:
		for (i = 0; i < count; ++i) {
			data[i] = scale * ((const s8 *)encoded)[i];
		}
		break;
	case 2:
		for (i = 0; i < count; ++i) {
			data[i] = scale * ((const u16 *)encoded)[i];
		}
		break;
	case 3:
		for (i = 0; i < count; ++i) {
			data[i] = scale * ((const s16 *)encoded)[i];
		}
		break;
	case 4:
		for (i = 0; i < count; ++i) {
			data[i] = ((const f32 *)encoded)[i];
		}
		break;
	}
}

static inline u32 VectorSize(u8 type)
{
	switch (type) {
	case 0:
	case 1:
		return 3;
	case 2:
	case 3:
		return 6;
	case 4:
		return 12;
	default:
		return 0;
	}
}

static inline u32 ScaleTangentSize(ANIMTrack *track, u32 vectorSize)
{
	if (track->type & ANIM_SCALE) {
		u8 mode = (track->interpolation >> 2) & 3;

		if (mode == 2) {
			return 2 * vectorSize;
		}
		if (mode == 3) {
			return 2 * vectorSize + 4;
		}
	}
	return 0;
}

static inline f32 FrameFraction(ANIMState *state, ANIMKeyFrame *first, ANIMKeyFrame *second)
{
	f32 elapsed = state->time - first->time;

	if (elapsed == 0.0f) {
		return 0.0f;
	}
	if (second->time > first->time) {
		return elapsed / (second->time - first->time);
	}
	return elapsed / (state->track->duration - first->time);
}

static inline f32 Bezier(f32 a, f32 b, f32 outgoing, f32 incoming, f32 t)
{
	f32 u = 1.0f - t;
	f32 square = t * t;
	f32 first = (u * a + (3.0f * t) * (outgoing + a)) * u;
	f32 second = (3.0f * square) * (incoming + b);

	return (first + second) * u + (t * square) * b;
}

static inline f32 Hermite(f32 a, f32 b, f32 outgoing, f32 incoming, f32 t)
{
	f32 square = t * t;
	f32 cube = square * t;
	f32 endpoint = 2.0f * cube - 3.0f * square;
	f32 outWeight = cube + (t - 2.0f * square);
	f32 inWeight = cube - square;

	return ((-endpoint * b + (1.0f + endpoint) * a) + outWeight * outgoing) + inWeight * incoming;
}

static inline void AnimateVector(ANIMState *state, ANIMKeyFrame *first, ANIMKeyFrame *second,
                                 u32 valueOffset, u32 tangentOffset, u8 mode,
                                 f32 *value)
{
	u8 type = state->track->quantization >> 4;
	f32 scale = 1.0f / (1 << (state->track->quantization & 15));
	u32 size;
	u32 elementSize;
	f32 from[3], to[3], outgoing[3], incoming[3];
	f32 t, easeIn, easeOut;
	u32 i;

	switch (type) {
	case 0:
	case 1:
		elementSize = 1;
		break;
	case 2:
	case 3:
		elementSize = 2;
		break;
	case 4:
		elementSize = 4;
		break;
	default:
		elementSize = 0;
		break;
	}
	size = 3 * elementSize;
	GetData(type, first->value + valueOffset, from, 3, scale);
	GetData(type, second->value + valueOffset, to, 3, scale);
	t = FrameFraction(state, first, second);
	switch (mode) {
	case 0:
		value[0] = from[0];
		value[1] = from[1];
		value[2] = from[2];
		break;
	case 1:
		for (i = 0; i < 3; ++i) {
			f32 target = to[i];

			value[i] = (1.0f - t) * from[i] + t * target;
		}
		break;
	case 2:
		GetData(type, first->tangent + tangentOffset + size, outgoing, 3, scale);
		GetData(type, second->tangent + tangentOffset, incoming, 3, scale);
		for (i = 0; i < 3; ++i) {
			value[i] = Bezier(from[i], to[i], outgoing[i], incoming[i], t);
		}
		break;
	case 3:
		GetData(type, first->tangent + tangentOffset + size, outgoing, 3, scale);
		GetData(EaseType, first->tangent + tangentOffset + 2 * size + 2, &easeIn, 1, EaseShift);
		GetData(type, second->tangent + tangentOffset, incoming, 3, scale);
		GetData(EaseType, second->tangent + tangentOffset + 2 * size, &easeOut, 1, EaseShift);
		t = Ease(t, easeIn, easeOut);
		value[0] = Hermite(from[0], to[0], outgoing[0], incoming[0], t);
		value[1] = Hermite(from[1], to[1], outgoing[1], incoming[1], t);
		value[2] = Hermite(from[2], to[2], outgoing[2], incoming[2], t);
		break;
	default:
		_error("Unknown interpolation setting!");
		break;
	}
}

static void DoTranslationAnimation(ANIMState *state, ANIMKeyFrame *first, ANIMKeyFrame *second)
{
	ANIMTrack *track = state->track;
	u8 quantization = track->quantization;
	f32 scale = 1.0f / (1 << (quantization & 15));
	u8 type = quantization >> 4;
	u32 elementSize;
	u32 size;
	u32 valueOffset = 0;
	u32 tangentOffset;
	f32 incoming[3], outgoing[3], value[3], to[3], from[3];
	f32 easeIn, easeOut;
	f32 elapsed, t;

	switch (type) {
	case 0:
	case 1:
		elementSize = 1;
		break;
	case 2:
	case 3:
		elementSize = 2;
		break;
	case 4:
		elementSize = 4;
		break;
	default:
		elementSize = 0;
		break;
	}
	size = 3 * elementSize;
	if (track->type & ANIM_SCALE) {
		valueOffset = size;
	}
	if (track->type & ANIM_ROTATION) {
		valueOffset += size;
	}
	if (track->type & ANIM_QUAT) {
		valueOffset += 8;
	}
	GetData(type, first->value + valueOffset, from, 3, scale);
	GetData(type, second->value + valueOffset, to, 3, scale);

	elapsed = state->time - first->time;
	t = 0.0f;
	if (elapsed != 0.0f) {
		if (second->time > first->time) {
			t = elapsed / (second->time - first->time);
		} else {
			t = elapsed / (state->track->duration - first->time);
		}
	}
	track = state->track;
	tangentOffset = 0;
	if (track->type & ANIM_SCALE) {
		u32 mode = (track->interpolation >> 2) & 3;

		if (mode == 2) {
			tangentOffset = 2 * size;
		}
		if (mode == 3) {
			tangentOffset = 2 * size + 4;
		}
	}
	if (track->type & ANIM_QUAT) {
		u32 mode = (track->interpolation >> 4) & 7;

		if (mode == 4) {
			tangentOffset += 16;
		}
		if (mode == 5) {
			tangentOffset += 20;
		}
	} else if (track->type & ANIM_ROTATION) {
		u32 mode = (track->interpolation >> 4) & 7;

		if (mode == 2) {
			tangentOffset += 2 * size;
		}
		if (mode == 3) {
			tangentOffset += 2 * size;
			tangentOffset += 4;
		}
	}
	switch (track->interpolation & 3) {
	case 0:
		value[0] = from[0];
		value[1] = from[1];
		value[2] = from[2];
		break;
	case 1: {
		f32 u = 1.0f - t;

		value[0] = u * from[0] + t * to[0];
		value[1] = u * from[1] + t * to[1];
		value[2] = u * from[2] + t * to[2];
		break;
	}
	case 2: {
		f32 u, square, cube, firstWeight, secondWeight;

		GetData(type, first->tangent + (tangentOffset + size), outgoing, 3, scale);
		GetData(type, second->tangent + tangentOffset, incoming, 3, scale);
		u = 1.0f - t;
		square = t * t;
		cube = t * square;
		firstWeight = 3.0f * t;
		secondWeight = 3.0f * square;
		value[0] = u * (u * (u * from[0] + firstWeight * (outgoing[0] + from[0])) + secondWeight * (incoming[0] + to[0])) + cube * to[0];
		value[1] = u * (u * (u * from[1] + firstWeight * (outgoing[1] + from[1])) + secondWeight * (incoming[1] + to[1])) + cube * to[1];
		value[2] = u * (u * (u * from[2] + firstWeight * (outgoing[2] + from[2])) + secondWeight * (incoming[2] + to[2])) + cube * to[2];
		break;
	}
	case 3: {
		Ptr tangent = first->tangent + (tangentOffset + size);
		f32 square, cube, endpoint, fromWeight, toWeight, outWeight, inWeight;

		GetData(type, tangent, outgoing, 3, scale);
		GetData(EaseType, tangent + (size + 2), &easeIn, 1, EaseShift);
		GetData(type, second->tangent + tangentOffset, incoming, 3, scale);
		GetData(EaseType, second->tangent + (tangentOffset + 2 * size), &easeOut, 1, EaseShift);
		t = Ease(t, easeIn, easeOut);
		square = t * t;
		cube = square * t;
		endpoint = 2.0f * cube - 3.0f * square;
		fromWeight = 1.0f + endpoint;
		toWeight = -endpoint;
		outWeight = cube + (t - 2.0f * square);
		inWeight = -square + cube;
		value[0] = toWeight * to[0] + fromWeight * from[0] + outWeight * outgoing[0] + inWeight * incoming[0];
		value[1] = toWeight * to[1] + fromWeight * from[1] + outWeight * outgoing[1] + inWeight * incoming[1];
		value[2] = toWeight * to[2] + fromWeight * from[2] + outWeight * outgoing[2] + inWeight * incoming[2];
		break;
	}
	default:
		_error("Unknown interpolation setting!");
		break;
	}
	CTRLSetTranslation(state->control, value[0], value[1], value[2]);
}

static void DoScaleAnimation(ANIMState *state, ANIMKeyFrame *first, ANIMKeyFrame *second)
{
	f32 value[3];

	AnimateVector(state, first, second, 0, 0, (state->track->interpolation >> 2) & 3, value);
	CTRLSetScale(state->control, value[0], value[1], value[2]);
}

static void DoEulerAnimation(ANIMState *state, ANIMKeyFrame *first, ANIMKeyFrame *second)
{
	ANIMTrack *track = state->track;
	u8 quantization = track->quantization;
	f32 scale = 1.0f / (1 << (quantization & 15));
	u8 type = quantization >> 4;
	u32 elementSize;
	u32 size;
	u32 valueOffset = 0;
	u32 tangentOffset;
	f32 incoming[3], outgoing[3], value[3], to[3], from[3];
	f32 elapsed, t;

	switch (type) {
	case 0:
	case 1:
		elementSize = 1;
		break;
	case 2:
	case 3:
		elementSize = 2;
		break;
	case 4:
		elementSize = 4;
		break;
	default:
		elementSize = 0;
		break;
	}
	size = 3 * elementSize;
	if (track->type & ANIM_SCALE) {
		valueOffset = size;
	}
	GetData(type, first->value + valueOffset, from, 3, scale);
	GetData(type, second->value + valueOffset, to, 3, scale);

	elapsed = state->time - first->time;
	t = 0.0f;
	if (elapsed != 0.0f) {
		if (second->time > first->time) {
			t = elapsed / (second->time - first->time);
		} else {
			t = elapsed / (state->track->duration - first->time);
		}
	}
	track = state->track;
	tangentOffset = 0;
	if (track->type & ANIM_SCALE) {
		u32 mode = (track->interpolation >> 2) & 3;

		if (mode == 2) {
			tangentOffset = 2 * size;
		}
		if (mode == 3) {
			tangentOffset = 2 * size + 4;
		}
	}
	switch ((track->interpolation >> 4) & 7) {
	case 0:
		value[0] = from[0];
		value[1] = from[1];
		value[2] = from[2];
		break;
	case 1: {
		f32 u = 1.0f - t;
		u32 i;

		for (i = 0; i < 3; ++i) {
			f32 delta = from[i] - to[i];

			if (delta > 180.0f) {
				from[i] -= 360.0f;
			} else if (delta < -180.0f) {
				to[i] -= 360.0f;
			}
			value[i] = u * from[i] + t * to[i];
		}
		break;
	}
	case 2: {
		f32 u, square, cube, firstWeight, secondWeight;

		GetData(type, first->tangent + (tangentOffset + size), outgoing, 3, scale);
		GetData(type, second->tangent + tangentOffset, incoming, 3, scale);
		u = 1.0f - t;
		square = t * t;
		cube = t * square;
		firstWeight = 3.0f * t;
		secondWeight = 3.0f * square;
		value[0] = u * (u * (u * from[0] + firstWeight * (outgoing[0] + from[0])) + secondWeight * (incoming[0] + to[0])) + cube * to[0];
		value[1] = u * (u * (u * from[1] + firstWeight * (outgoing[1] + from[1])) + secondWeight * (incoming[1] + to[1])) + cube * to[1];
		value[2] = u * (u * (u * from[2] + firstWeight * (outgoing[2] + from[2])) + secondWeight * (incoming[2] + to[2])) + cube * to[2];
		break;
	}
	case 3:
		_error("Hermite interpolation not yet supported for Euler angles");
		break;
	default:
		_error("Unknown interpolation setting!");
		break;
	}
	CTRLSetRotation(state->control, value[0], value[1], value[2]);
}

static void DoQuatAnimation(ANIMState *state, ANIMKeyFrame *first, ANIMKeyFrame *second)
{
	ANIMTrack *track = state->track;
	u32 size = VectorSize(track->quantization >> 4);
	u32 offset = (track->type & ANIM_SCALE) ? size : 0;
	Quaternion from, to, outgoing, incoming, fromTo, tangents, value;
	f32 t, easeIn, easeOut, blend;

	GetData(QuatType, first->value + offset, &from.x, 4, QuatShift);
	GetData(QuatType, second->value + offset, &to.x, 4, QuatShift);
	t = FrameFraction(state, first, second);
	offset = ScaleTangentSize(track, size);
	switch ((track->interpolation >> 4) & 7) {
	case 5:
		GetData(EaseType, second->tangent + offset + 16, &easeOut, 1, EaseShift);
		GetData(EaseType, first->tangent + offset + 18, &easeIn, 1, EaseShift);
		t = Ease(t, easeIn, easeOut);
	case 4:
		GetData(QuatType, first->tangent + offset + 8, &outgoing.x, 4, QuatShift);
		GetData(QuatType, second->tangent + offset, &incoming.x, 4, QuatShift);
		blend = (2.0f * (1.0f - t)) * t;
		Slerp(&from, &to, &fromTo, t);
		Slerp(&outgoing, &incoming, &tangents, t);
		Slerp(&fromTo, &tangents, &value, blend);
		break;
	case 6:
		Slerp(&from, &to, &value, t);
		break;
	case 0:
		value = from;
		break;
	default:
		_error("Unknown interpolation setting!");
		break;
	}
	CTRLSetQuat(state->control, value.x, value.y, value.z, value.w);
}

#pragma dont_inline on
void ANIMTick(ANIMState *state)
{
	ANIMKeyFrame *current, *next;
	u32 i;
	f32 scale;

	if (state == NULL) {
		return;
	}
	ANIMGetKeyFrameFromTrack(state->track, state->time, &current, &next);
	if (state->track->type & ANIM_MATRIX) {
		scale = 1.0f / (1 << (state->track->quantization & 15));
		for (i = 0; i < 12; ++i) {
			((f32 *)current->value)[i] *= scale;
		}
		CTRLSetMatrix(state->control, (MtxPtr)current->value);
		return;
	}
	if (state->track->type & ANIM_SCALE) {
		DoScaleAnimation(state, current, next);
	}
	if (state->track->type & ANIM_QUAT) {
		DoQuatAnimation(state, current, next);
	} else if (state->track->type & ANIM_ROTATION) {
		DoEulerAnimation(state, current, next);
	}
	if (state->track->type & ANIM_TRANSLATION) {
		DoTranslationAnimation(state, current, next);
	}
	state->time += state->speed;
	if (state->time > state->track->duration) {
		state->time -= state->track->duration;
	}
}

#pragma dont_inline reset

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
