#include "disc.h"
#include "byte_order.hpp"
#include <dolphin/os/OSAlloc.h>

#include <algorithm>
#include <bit>
#include <new>
#include <cstring>
#include <stdexcept>

namespace {

void require(bool condition, const char* message)
{
	if (!condition)
		throw std::runtime_error(message);
}

struct Input {
	const u8* bytes;
	size_t size;

	explicit Input(DiscFile file) : bytes(static_cast<const u8*>(file.data)), size(file.size)
	{
		require(bytes != nullptr, "Missing disc data");
	}

	const u8* at(size_t offset, size_t length) const
	{
		require(offset <= size && length <= size - offset, "Disc data out of range");
		return bytes + offset;
	}

	u8 byte(size_t offset) const { return *at(offset, 1); }

	u16 half(size_t offset) const
	{
		auto p = at(offset, 2);
		return (p[0] << 8) | p[1];
	}

	u32 word(size_t offset) const
	{
		return disc::word(at(offset, 4));
	}

	float real(size_t offset) const { return std::bit_cast<float>(word(offset)); }

	size_t table(size_t offset, size_t count, size_t stride) const
	{
		require(!count || offset, "Missing table");
		at(offset, count * stride);
		return offset;
	}
};

struct Block {
	const Input& in;
	Ptr base;
	size_t used = 0;
	size_t capacity;
	size_t start;
	size_t end;

	Block(const Input& input, size_t nativeSize, size_t firstPayload, size_t extra = 0)
	    : in(input), capacity((nativeSize + 31) & ~size_t(31)), start(firstPayload & ~size_t(31)), end(in.size + extra)
	{
		require(firstPayload <= in.size && capacity + end - start <= INT32_MAX - 64, "Invalid disc allocation");
		base = static_cast<Ptr>(OSAlloc(static_cast<u32>(capacity + end - start)));
		if (!base)
			throw std::bad_alloc();
		std::memset(base, 0, capacity + end - start);
	}

	~Block()
	{
		if (base)
			OSFree(base);
	}

	template <typename T>
	T* make(size_t count = 1)
	{
		if (!count)
			return nullptr;
		used = (used + alignof(T) - 1) & ~(alignof(T) - 1);
		auto offset = used;
		used += count * sizeof(T);
		require(used <= capacity, "Native table overflow");
		return reinterpret_cast<T*>(base + offset);
	}

	Ptr data(size_t offset, size_t length) const
	{
		if (!offset && !length)
			return nullptr;
		require(offset && offset >= start && offset <= end && length <= end - offset, "Invalid payload range");
		Ptr dest = base + capacity + (offset - start);
		if (offset < in.size)
			std::memcpy(dest, in.at(offset, length), length);
		return dest;
	}

	Ptr string(size_t offset) const
	{
		auto p = in.at(offset, 1);
		auto zero = static_cast<const u8*>(std::memchr(p, 0, in.size - offset));
		require(zero, "Missing string terminator");
		return data(offset, zero - p + 1);
	}

	template <typename T>
	T* release(T* result)
	{
		base = nullptr;
		return result;
	}
};

template <typename T>
T* reference(size_t offset, T* array, size_t start, size_t stride, size_t count, size_t length = 1)
{
	if (!offset && !length)
		return nullptr;
	require(offset >= start && (offset - start) % stride == 0, "Invalid table reference");
	size_t index = (offset - start) / stride;
	require(index <= count && length <= count - index, "Table reference out of range");
	return array + index;
}

Ptr samples(Block& block, size_t offset, size_t count)
{
	if (!count)
		return nullptr;
	require(offset % 2 == 0, "Unaligned animation samples");
	Ptr p = block.data(offset, 2 * count);
	for (size_t i = 0; i < count; ++i) {
		u16 value = block.in.half(offset + 2 * i);
		std::memcpy(p + 2 * i, &value, sizeof(value));
	}
	return p;
}

size_t vectorTangents(int mode)
{
	return mode == 3 ? 8 : mode == 2 ? 6 : 0;
}

void decodeFrames(Block& block, ANIMTrack& t, size_t offset)
{
	const Input& in = block.in;
	require((t.quantization >> 4) == 3 && !(t.type & ~(ANIM_TRANSLATION | ANIM_SCALE | ANIM_QUAT)),
	        "Unsupported animation track");
	size_t values = 0, tangents = 0;
	if (t.type & ANIM_SCALE) {
		values += 3;
		tangents += vectorTangents((t.interpolation >> 2) & 3);
	}
	if (t.type & ANIM_QUAT) {
		values += 4;
		int mode = (t.interpolation >> 4) & 7;
		tangents += mode == 5 ? 10 : mode == 4 ? 8 : 0;
	}
	if (t.type & ANIM_TRANSLATION) {
		values += 3;
		tangents += vectorTangents(t.interpolation & 3);
	}
	for (size_t i = 0; i < t.frameCount; ++i, offset += 12) {
		auto& frame = t.frames[i];
		frame.time = in.real(offset);
		frame.value = samples(block, in.word(offset + 4), values);
		frame.tangent = samples(block, in.word(offset + 8), tangents);
	}
}

}

ActorLayout* PCDecodeActor(DiscFile file)
{
	Input in(file);
	require(in.word(0) == 0x7b7960, "Invalid ACT version");
	size_t count = in.half(6);
	in.table(32, count, 28);
	size_t first = in.word(16) ? in.word(16) : in.size;
	if (in.word(24))
		first = std::min<size_t>(first, in.word(28));
	Block block(in, sizeof(ActorLayout) + count * (sizeof(BoneLayout) + sizeof(Control)), first);
	auto actor = block.make<ActorLayout>();
	auto bones = block.make<BoneLayout>(count);
	auto bone = [&](size_t p) {
		return p ? reference(p, bones, 32, 28, count) : nullptr;
	};
	actor->version = in.word(0);
	actor->id = in.half(4);
	actor->boneCount = count;
	actor->reserved = in.word(8);
	actor->root = bone(in.word(12));
	if (auto name = in.word(16))
		actor->geometryName = block.string(name);
	actor->skinId = in.half(20);
	actor->userDataSize = in.word(24);
	actor->userData = block.data(in.word(28), actor->userDataSize);
	for (size_t i = 0; i < count; ++i) {
		size_t p = 32 + i * 28;
		auto& b = bones[i];
		if (size_t c = in.word(p)) {
			b.control = block.make<Control>();
			b.control->type = in.byte(c);
			static_assert(sizeof(Control::data) == 48);
			float components[12];
			for (size_t k = 0; k < 12; ++k)
				components[k] = in.real(c + 4 + k * 4);
			std::memcpy(&b.control->data, components, sizeof(components));
		}
		b.branch.Prev = reinterpret_cast<Ptr>(bone(in.word(p + 4)));
		b.branch.Next = reinterpret_cast<Ptr>(bone(in.word(p + 8)));
		b.branch.Parent = reinterpret_cast<Ptr>(bone(in.word(p + 12)));
		b.branch.Children = reinterpret_cast<Ptr>(bone(in.word(p + 16)));
		b.geometryId = in.half(p + 20);
		b.boneId = in.half(p + 22);
		b.inheritsTransform = in.byte(p + 24);
		b.drawOrder = in.byte(p + 25);
	}
	return block.release(actor);
}

ANIMBank* PCDecodeAnimation(DiscFile file)
{
	Input in(file);
	require(in.word(0) == 0x7b7960, "Invalid ANM version");
	size_t ns = in.half(10), nt = in.half(12), nf = in.half(14);
	size_t sequences = in.table(in.word(4), ns, 12);
	size_t tracks = in.table(sequences + ns * 12, nt, 16);
	size_t frames = in.table(tracks + nt * 16, nf, 12);
	size_t bytes = sizeof(ANIMBank) + ns * sizeof(ANIMSequence) + nt * sizeof(ANIMTrack) + nf * sizeof(ANIMKeyFrame);
	Block block(in, bytes, frames + nf * 12);
	auto bank = block.make<ANIMBank>();
	bank->version = in.word(0);
	bank->id = in.half(8);
	bank->sequenceCount = ns;
	bank->trackCount = nt;
	bank->frameCount = nf;
	bank->userDataSize = in.word(16);
	bank->userData = block.data(in.word(20), bank->userDataSize);
	bank->sequences = block.make<ANIMSequence>(ns);
	auto trackTable = block.make<ANIMTrack>(nt);
	auto frameTable = block.make<ANIMKeyFrame>(nf);
	for (size_t i = 0; i < ns; ++i) {
		size_t p = sequences + i * 12;
		auto& seq = bank->sequences[i];
		seq.name = block.string(in.word(p));
		seq.trackCount = in.half(p + 8);
		seq.tracks = reference(in.word(p + 4), trackTable, tracks, 16, nt, seq.trackCount);
	}
	for (size_t i = 0; i < nt; ++i) {
		size_t p = tracks + i * 16;
		auto& t = trackTable[i];
		t.duration = in.real(p);
		t.frameCount = in.half(p + 8);
		t.id = in.half(p + 10);
		t.quantization = in.byte(p + 12);
		t.type = in.byte(p + 13);
		t.interpolation = in.byte(p + 14);
		t.loop = in.byte(p + 15);
		t.frames = reference(in.word(p + 4), frameTable, frames, 12, nf, t.frameCount);
		decodeFrames(block, t, in.word(p + 4));
	}
	return block.release(bank);
}

namespace {

size_t imageBytes(const TEXHeader& t)
{
	require(t.width && t.height && t.maxLOD <= 10 && t.minLOD <= t.maxLOD, "Invalid TPL dimensions or LOD");
	size_t tw = 4, th = 4, bytes = 32;
	switch (t.format) {
	case GX_TF_I4:
	case GX_TF_CMPR:
	case GX_TF_C4:
		tw = th = 8;
		break;
	case GX_TF_I8:
	case GX_TF_IA4:
	case GX_TF_C8:
		tw = 8;
		break;
	case GX_TF_RGBA8:
		bytes = 64;
		break;
	case GX_TF_IA8:
	case GX_TF_RGB565:
	case GX_TF_RGB5A3:
	case GX_TF_C14X2:
		break;
	default:
		throw std::runtime_error("Unsupported TPL texture format");
	}
	size_t width = t.width, height = t.height, total = 0;
	for (int level = 0; level <= t.maxLOD; ++level) {
		total += ((width + tw - 1) / tw) * ((height + th - 1) / th) * bytes;
		if (width == 1 && height == 1)
			break;
		if (width > 1)
			width >>= 1;
		if (height > 1)
			height >>= 1;
	}
	return total;
}

size_t geometryBytes(const Input& in, size_t descriptors, size_t count)
{
	size_t bytes = sizeof(GEOPalette) + count * sizeof(GEODescriptor);
	for (size_t i = 0; i < count; ++i) {
		size_t p = in.word(descriptors + 8 * i);
		bytes += sizeof(GEOLayout);
		if (in.word(p))
			bytes += sizeof(GEOArray);
		if (in.word(p + 4))
			bytes += sizeof(GEOArray) + alignof(GEOArray);
		bytes += in.byte(p + 20) * sizeof(GEOTexture);
		if (in.word(p + 12))
			bytes += sizeof(GEONormal);
		if (auto q = in.word(p + 16))
			bytes += sizeof(GEOPrimitive) + in.half(p + q + 8) * sizeof(GEODisplayState);
	}
	return bytes;
}

Ptr attributes(Block& block, size_t layout, size_t p, u16& count, u8& quantization, u8& components, bool color = false)
{
	auto& in = block.in;
	count = in.half(p + 4);
	quantization = in.byte(p + 6);
	components = in.byte(p + 7);
	size_t offset = in.word(p);
	if (!offset)
		return nullptr;
	if (color) {
		require(quantization == 0 || quantization == 0x30, "Unsupported GPL packed color");
		if (count == 1) {
			auto material = block.make<u16>();
			*material = in.half(layout + offset);
			return reinterpret_cast<Ptr>(material);
		}
		return block.data(layout + offset, count * 2);
	}
	require((quantization >> 4) == GX_S16, "Unsupported GPL component size");
	return block.data(layout + offset, count * components * 2);
}

GEOArray* array(Block& block, size_t layout, size_t offset, bool color)
{
	if (!offset)
		return nullptr;
	auto a = block.make<GEOArray>();
	a->data = attributes(block, layout, layout + offset, a->count, a->quantizeInfo, a->components, color);
	return a;
}

GEOPrimitive* primitives(Block& block, size_t layout, size_t p)
{
	auto& in = block.in;
	auto prim = block.make<GEOPrimitive>();
	if (size_t bank = in.word(p))
		prim->primitiveBank = block.data(layout + bank, 1);
	prim->stateCount = in.half(p + 8);
	size_t states = in.table(layout + in.word(p + 4), prim->stateCount, 16);
	prim->states = block.make<GEODisplayState>(prim->stateCount);
	for (size_t i = 0; i < prim->stateCount; ++i) {
		size_t q = states + i * 16;
		auto& state = prim->states[i];
		state.id = in.byte(q);
		state.value = in.word(q + 4);
		size_t list = in.word(q + 8);
		state.displayListSize = in.word(q + 12);
		state.displayList = block.data(list ? layout + list : 0, state.displayListSize);
	}
	return prim;
}

}

TEXPalette* PCDecodeTexture(DiscFile file)
{
	Input in(file);
	require(in.word(0) == 0x20af30, "Invalid TPL version");
	size_t count = in.word(4);
	size_t descriptors = in.table(in.word(8), count, 8);
	size_t first = in.size;
	for (size_t i = 0; i < count; ++i) {
		size_t p = in.word(descriptors + 8 * i);
		first = std::min<size_t>(first, in.word(p + 8));
		if (size_t q = in.word(descriptors + 8 * i + 4))
			first = std::min<size_t>(first, in.word(q + 8));
	}
	size_t blank = 0;
	if (in.size == 64 && count == 1 && in.word(descriptors) == 20 && in.word(28) == in.size
	    && in.half(20) == 480 && in.half(22) == 640 && in.word(24) == GX_TF_RGB565 && in.byte(54) == 7) {
		TEXHeader header{};
		header.width = 640;
		header.height = 480;
		header.format = GX_TF_RGB565;
		header.maxLOD = 7;
		blank = imageBytes(header);
	}
	Block block(in, sizeof(TEXPalette) + count * (sizeof(TEXDescriptor) + sizeof(TEXHeader) + sizeof(CLUTHeader)), first, blank);
	auto palette = block.make<TEXPalette>();
	palette->versionNumber = in.word(0);
	palette->numDescriptors = count;
	palette->descriptorArray = block.make<TEXDescriptor>(count);
	for (size_t i = 0; i < count; ++i) {
		auto& desc = palette->descriptorArray[i];
		size_t p = in.word(descriptors + 8 * i);
		require(p != 0, "Missing TPL texture header");
		auto t = desc.textureHeader = block.make<TEXHeader>();
		t->height = in.half(p);
		t->width = in.half(p + 2);
		t->format = in.word(p + 4);
		t->wrapS = static_cast<GXTexWrapMode>(in.word(p + 12));
		t->wrapT = static_cast<GXTexWrapMode>(in.word(p + 16));
		t->minFilter = static_cast<GXTexFilter>(in.word(p + 20));
		t->magFilter = static_cast<GXTexFilter>(in.word(p + 24));
		t->LODBias = in.real(p + 28);
		t->edgeLODEnable = in.byte(p + 32);
		t->minLOD = in.byte(p + 33);
		t->maxLOD = in.byte(p + 34);
		t->unpacked = 1;
		t->data = block.data(in.word(p + 8), imageBytes(*t));
		if (size_t q = in.word(descriptors + 8 * i + 4)) {
			auto clut = desc.CLUTHeader = block.make<CLUTHeader>();
			clut->numEntries = in.half(q);
			clut->unpacked = 1;
			clut->format = static_cast<GXTlutFmt>(in.word(q + 4));
			clut->data = block.data(in.word(q + 8), 2 * clut->numEntries);
		}
	}
	return block.release(palette);
}

GEOPalette* PCDecodeGeometry(DiscFile file)
{
	Input in(file);
	require(in.word(0) == 0xb749e0, "Invalid GPL version");
	size_t count = in.word(12);
	size_t descriptors = in.table(in.word(16), count, 8);
	Block block(in, geometryBytes(in, descriptors, count), descriptors + count * 8);
	auto geo = block.make<GEOPalette>();
	geo->version = in.word(0);
	geo->userDataSize = in.word(4);
	geo->userData = block.data(in.word(8), geo->userDataSize);
	geo->descriptorCount = count;
	geo->descriptors = block.make<GEODescriptor>(count);
	for (size_t i = 0; i < count; ++i) {
		auto& desc = geo->descriptors[i];
		desc.name = block.string(in.word(descriptors + i * 8 + 4));
		size_t p = in.word(descriptors + i * 8);
		auto layout = desc.layout = block.make<GEOLayout>();
		layout->positions = array(block, p, in.word(p), false);
		layout->colors = array(block, p, in.word(p + 4), true);
		layout->textureCount = in.byte(p + 20);
		layout->textures = block.make<GEOTexture>(layout->textureCount);
		size_t textures = p + in.word(p + 8);
		for (size_t j = 0; j < layout->textureCount; ++j) {
			size_t q = textures + 16 * j;
			auto& t = layout->textures[j];
			t.coordinates = attributes(block, p, q, t.count, t.quantizeInfo, t.components);
			if (size_t name = in.word(q + 8))
				t.paletteName = block.string(p + name);
		}
		if (size_t normal = in.word(p + 12)) {
			auto n = layout->normals = block.make<GEONormal>();
			n->data = attributes(block, p, p + normal, n->count, n->quantizeInfo, n->components);
			n->ambient = in.real(p + normal + 8);
		}
		if (size_t prim = in.word(p + 16))
			layout->primitives = primitives(block, p, p + prim);
	}
	return block.release(geo);
}
