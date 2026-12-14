#include <charPipeline/anim.h>
#include <charPipeline/file.h>
#include <math.h>

static f32 QuatShift = 1.0f / 16384.0f;
static f32 EaseShift = 1.0f / 16384.0f;
static u8 QuatType = 3;
static u8 EaseType = 3;
static void Slerp(Quaternion *first, Quaternion *second, Quaternion *result, f32 t)
{
	f32 cosine;
	f32 angle;
	f32 invSine;
	f32 a;
	f32 b;
	const f32 epsilon = 0.000001f;
	const f32 halfPi = 1.57079632679f;

	cosine = first->x * second->x + first->y * second->y
	         + first->z * second->z + first->w * second->w;
	if (1.0f + cosine > epsilon) {
		if (1.0f - cosine > epsilon) {
			angle = acosf(cosine);
			cosine = t * angle;
			invSine = 1.0f / sinf(angle);
			a = invSine * sinf(angle - cosine);
			b = invSine * sinf(cosine);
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
		cosine = halfPi * t;
		a = sinf(halfPi - cosine);
		b = sinf(cosine);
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
		return;
	case 1:
		for (i = 0; i < count; ++i) {
			data[i] = scale * ((const s8 *)encoded)[i];
		}
		return;
	case 2:
		for (i = 0; i < count; ++i) {
			data[i] = scale * ((const u16 *)encoded)[i];
		}
		return;
	case 3:
		for (i = 0; i < count; ++i) {
			data[i] = scale * ((const s16 *)encoded)[i];
		}
		return;
	case 4:
		for (i = 0; i < count; ++i) {
			data[i] = ((const f32 *)encoded)[i];
		}
		return;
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

	if (!elapsed) {
		return 0.0f;
	}
	if (second->time > first->time) {
		return elapsed / (second->time - first->time);
	}
	return elapsed / (state->track->duration - first->time);
}

static inline void BezierVector(const f32 *from, const f32 *to, f32 t,
                                const f32 *outgoing, const f32 *incoming, f32 *value)
{
	f32 u = 1.0f - t;
	f32 square = t * t;
	u32 i;

	for (i = 0; i < 3; ++i) {
		f32 out = outgoing[i] + from[i];
		f32 in = incoming[i] + to[i];

		value[i] = u * ((3.0f * square * in) + (u * ((u * from[i]) + (3.0f * t * out)))) + (t * square * to[i]);
	}
}

static inline void HermiteBasis(f32 t, f32 *basis)
{
	f32 square = t * t;
	f32 cube = square * t;
	f32 endpoint = 2.0f * cube - 3.0f * square;

	basis[0] = 1.0f + endpoint;
	basis[1] = -endpoint;
	basis[2] = cube + (t - 2.0f * square);
	basis[3] = -square + cube;
}

static inline void HermiteVector(const f32 *from, const f32 *to, const f32 *basis,
                                 const f32 *outgoing, const f32 *incoming, f32 *value)
{
	u32 i;

	for (i = 0; i < 3; ++i) {
		value[i] = basis[3] * incoming[i] + (basis[2] * outgoing[i] + (basis[0] * from[i] + basis[1] * to[i]));
	}
}

static void DoTranslationAnimation(ANIMState *state, ANIMKeyFrame *first, ANIMKeyFrame *second)
{
	ANIMTrack *track = state->track;
	f32 scale = 1.0f / (1 << (track->quantization & 15));
	u8 type = track->quantization >> 4;
	u32 elementSize;
	u32 size;
	u32 offset;
	f32 from[3], to[3], value[3], outgoing[3], incoming[3];
	f32 easeIn, easeOut;
	Ptr tangent;
	f32 t;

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
	offset = 0;
	if (track->type & ANIM_SCALE) {
		offset = size;
	}
	if (track->type & ANIM_ROTATION) {
		offset += size;
	}
	if (track->type & ANIM_QUAT) {
		offset += 8;
	}
	GetData(type, first->value + offset, from, 3, scale);
	GetData(type, second->value + offset, to, 3, scale);

	t = FrameFraction(state, first, second);
	track = state->track;
	offset = 0;
	if (track->type & ANIM_SCALE) {
		u32 mode = (track->interpolation >> 2) & 3;

		if (mode == 2) {
			offset = 2 * size;
		}
		if (mode == 3) {
			offset = 2 * size + 4;
		}
	}
	if (track->type & ANIM_QUAT) {
		u32 mode = (track->interpolation >> 4) & 7;

		if (mode == 4) {
			offset += 16;
		}
		if (mode == 5) {
			offset += 20;
		}
	} else if (track->type & ANIM_ROTATION) {
		u32 mode = (track->interpolation >> 4) & 7;

		if (mode == 2) {
			offset += 2 * size;
		}
		if (mode == 3) {
			offset += 2 * size;
			offset += 4;
		}
	}
	switch (track->interpolation & 3) {
	case 0:
		value[0] = from[0];
		value[1] = from[1];
		value[2] = from[2];
		break;
	case 1: {
		u32 i;

		for (i = 0; i < 3; ++i) {
			value[i] = t * to[i] + (1.0f - t) * from[i];
		}
		break;
	}
	case 2: {
		GetData(type, first->tangent + (offset + size), outgoing, 3, scale);
		GetData(type, second->tangent + offset, incoming, 3, scale);
		BezierVector(from, to, t, outgoing, incoming, value);
		break;
	}
	case 3: {
		f32 basis[4];

		tangent = first->tangent + offset + size;
		GetData(type, tangent, outgoing, 3, scale);
		GetData(EaseType, tangent + size + 2, &easeIn, 1, EaseShift);
		tangent = second->tangent + offset;
		GetData(type, tangent, incoming, 3, scale);
		GetData(EaseType, tangent + 2 * size, &easeOut, 1, EaseShift);
		t = Ease(t, easeIn, easeOut);
		HermiteBasis(t, basis);
		HermiteVector(from, to, basis, outgoing, incoming, value);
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
	f32 scale = 1.0f / (1 << (state->track->quantization & 15));
	u8 type = state->track->quantization >> 4;
	u32 size;
	u32 elementSize;
	f32 from[3], to[3], value[3], outgoing[3], incoming[3];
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
	GetData(type, first->value, from, 3, scale);
	GetData(type, second->value, to, 3, scale);
	t = FrameFraction(state, first, second);
	switch ((u8)((state->track->interpolation >> 2) & 3)) {
	case 0:
		value[0] = from[0];
		value[1] = from[1];
		value[2] = from[2];
		break;
	case 1:
		for (i = 0; i < 3; ++i) {
			value[i] = t * to[i] + (1.0f - t) * from[i];
		}
		break;
	case 2:
		GetData(type, first->tangent + size, outgoing, 3, scale);
		GetData(type, second->tangent, incoming, 3, scale);
		BezierVector(from, to, t, outgoing, incoming, value);
		break;
	case 3: {
		Ptr data = first->tangent + size;

		GetData(type, data, outgoing, 3, scale);
		GetData(EaseType, data + size + 2, &easeIn, 1, EaseShift);
		GetData(type, second->tangent, incoming, 3, scale);
		GetData(EaseType, second->tangent + 2 * size, &easeOut, 1, EaseShift);
		t = Ease(t, easeIn, easeOut);
		{
			f32 basis[4];

			HermiteBasis(t, basis);
			HermiteVector(from, to, basis, outgoing, incoming, value);
		}
		break;
	}
	default:
		_error("Unknown interpolation setting!");
		break;
	}
	CTRLSetScale(state->control, value[0], value[1], value[2]);
}

static void DoEulerAnimation(ANIMState *state, ANIMKeyFrame *first, ANIMKeyFrame *second)
{
	ANIMTrack *track = state->track;
	f32 scale = 1.0f / (1 << (track->quantization & 15));
	u8 type = track->quantization >> 4;
	u32 elementSize;
	u32 size;
	u32 offset;
	f32 from[3], to[3], value[3], outgoing[3], incoming[3];
	f32 t;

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
	offset = 0;
	if (track->type & ANIM_SCALE) {
		offset = size;
	}
	GetData(type, first->value + offset, from, 3, scale);
	GetData(type, second->value + offset, to, 3, scale);

	t = FrameFraction(state, first, second);
	track = state->track;
	offset = 0;
	if (track->type & ANIM_SCALE) {
		u32 mode = (track->interpolation >> 2) & 3;

		if (mode == 2) {
			offset = 2 * size;
		}
		if (mode == 3) {
			offset = 2 * size + 4;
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
		GetData(type, first->tangent + (offset + size), outgoing, 3, scale);
		GetData(type, second->tangent + offset, incoming, 3, scale);
		BezierVector(from, to, t, outgoing, incoming, value);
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

static inline void Squad(Quaternion *from, Quaternion *outgoing, Quaternion *incoming,
                         Quaternion *to, f32 t, Quaternion *value)
{
	f32 blend;
	Quaternion fromTo, tangents;

	blend = (2.0f * (1.0f - t)) * t;
	Slerp(from, to, &fromTo, t);
	Slerp(outgoing, incoming, &tangents, t);
	Slerp(&fromTo, &tangents, value, blend);
}

static void DoQuatAnimation(ANIMState *state, ANIMKeyFrame *first, ANIMKeyFrame *second)
{
	ANIMTrack *track = state->track;
	u32 size = VectorSize(track->quantization >> 4);
	u32 offset;
	Quaternion value, from, to, outgoing, incoming;
	f32 easeOut, easeIn, t;

	offset = 0;
	if (track->type & ANIM_SCALE) {
		offset = size;
	}
	GetData(QuatType, first->value + offset, &from.x, 4, QuatShift);
	GetData(QuatType, second->value + offset, &to.x, 4, QuatShift);
	t = FrameFraction(state, first, second);
	track = state->track;
	offset = 0;
	if (track->type & ANIM_SCALE) {
		u32 mode = (track->interpolation >> 2) & 3;

		if (mode == 2) {
			offset = 2 * size;
		}
		if (mode == 3) {
			offset = 2 * size + 4;
		}
	}
	switch ((track->interpolation >> 4) & 7) {
	case 5:
		GetData(EaseType, second->tangent + offset + 16, &easeOut, 1, EaseShift);
		GetData(EaseType, first->tangent + offset + 18, &easeIn, 1, EaseShift);
		t = Ease(t, easeIn, easeOut);
	case 4:
		GetData(QuatType, first->tangent + offset + 8, &outgoing.x, 4, QuatShift);
		GetData(QuatType, second->tangent + offset, &incoming.x, 4, QuatShift);
		Squad(&from, &outgoing, &incoming, &to, t, &value);
		break;
	case 6:
		Slerp(&from, &to, &value, t);
		break;
	case 0:
		value.x = from.x;
		value.y = from.y;
		value.z = from.z;
		value.w = from.w;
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
