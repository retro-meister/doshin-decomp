extern "C" {
#include "disc.h"
#include <charPipeline/fileCache.h>
#include <dolphin/os/OSAlloc.h>
}
#include "Kyojin/stream.hpp"
#include "byte_order.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <new>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static void check(bool valid, const char* reason)
{
	if (!valid)
		throw std::runtime_error(reason);
}

static std::map<void*, size_t> allocations;
volatile OSHeapHandle __OSCurrHeap;

void* OSAllocFromHeap(OSHeapHandle, u32 size)
{
	void* ptr = ::operator new(size, std::align_val_t(32));
	allocations.emplace(ptr, size);
	return ptr;
}

void OSFreeToHeap(OSHeapHandle, void* ptr)
{
	check(allocations.erase(ptr) == 1, "Invalid free");
	::operator delete(ptr, std::align_val_t(32));
}

void C_MTXIdentity(Mtx) {}
void GXInitTexObj(GXTexObj*, const void*, u16, u16, GXTexFmt, GXTexWrapMode, GXTexWrapMode, GXBool) {}
void GXInitTexObjLOD(GXTexObj*, GXTexFilter, GXTexFilter, f32, f32, f32, GXBool, GXBool, GXAnisotropy) {}

static std::string lower(std::string s)
{
	for (char& c : s)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return s;
}

static std::map<std::string, fs::path> files;
static fs::path directory;
static std::vector<u8> input;

static DiscFile readFile(const fs::path& path)
{
	std::ifstream f(path, std::ios::binary);
	input.resize(fs::file_size(path));
	check(bool(f.read(reinterpret_cast<char*>(input.data()), input.size())), "Read failed");
	return {input.data(), static_cast<u32>(input.size())};
}

DiscFile PCReadFile(char* name)
{
	auto path = files.find(lower((directory / name).generic_string()));
	check(path != files.end(), "Missing referenced file");
	return readFile(path->second);
}

struct Range {
	uintptr_t base, end;

	explicit Range(void* root)
	    : base(reinterpret_cast<uintptr_t>(root)), end(base + allocations.at(root)) {}

	template <typename T>
	T* get(T* p, size_t n = 1) const
	{
		uintptr_t a = reinterpret_cast<uintptr_t>(p);
		check(a >= base && a <= end && a % alignof(T) == 0 && n <= (end - a) / sizeof(T), "Bad native pointer");
		return p;
	}

	void string(char* p) const
	{
		get(p);
		check(std::memchr(p, 0, end - reinterpret_cast<uintptr_t>(p)), "Bad string");
	}
};

static u32 inputWord(size_t offset)
{
	check(offset + 4 <= input.size(), "Bad reference offset");
	return disc::word(input.data() + offset);
}

static void texture(TEXPalette* palette, bool compareImage = false)
{
	Range r(palette);
	check(palette->versionNumber == 0x20af30 && palette->numDescriptors, "Bad palette");
	r.get(palette->descriptorArray, palette->numDescriptors);
	for (u32 i = 0; i < palette->numDescriptors; ++i) {
		auto& d = palette->descriptorArray[i];
		auto t = r.get(d.textureHeader);
		check(t->unpacked && t->width && t->height && std::isfinite(t->LODBias), "Bad image");
		unsigned w = t->width, h = t->height;
		unsigned tw = 4, th = 4;
		if (t->format == GX_TF_CMPR || t->format == GX_TF_I4 || t->format == GX_TF_C4)
			tw = th = 8;
		else if (t->format == GX_TF_I8 || t->format == GX_TF_C8 || t->format == GX_TF_IA4)
			tw = 8;
		size_t size = 0;
		for (int mip = 0; mip <= t->maxLOD; ++mip) {
			size += ((w + tw - 1) / tw) * ((h + th - 1) / th) * (t->format == GX_TF_RGBA8 ? 64 : 32);
			if (w == 1 && h == 1)
				break;
			w = std::max(1u, w / 2);
			h = std::max(1u, h / 2);
		}
		r.get(t->data, size);
		if (compareImage && input.size() != 64) {
			size_t header = inputWord(inputWord(8) + 8 * i);
			size_t image = inputWord(header + 8);
			check(image + size <= input.size() && !std::memcmp(t->data, input.data() + image, size), "Changed GX image");
		}
		if (d.CLUTHeader) {
			auto c = r.get(d.CLUTHeader);
			check(c->unpacked && c->numEntries, "Bad CLUT");
			r.get(c->data, 2 * c->numEntries);
		}
	}
}

static void geometry(GEOPalette* geo)
{
	Range r(geo);
	check(geo->version == 0xb749e0 && geo->descriptorCount, "Bad geometry");
	r.get(geo->descriptors, geo->descriptorCount);
	for (u32 i = 0; i < geo->descriptorCount; ++i) {
		auto& d = geo->descriptors[i];
		r.string(d.name);
		auto l = r.get(d.layout);
		auto pos = r.get(l->positions);
		check(pos->count && pos->components == 3, "Bad position count");
		r.get(pos->data, pos->count * 6);
		if (auto colors = l->colors) {
			r.get(colors);
			r.get(colors->data, colors->count * 2);
			if (colors->count == 1)
				r.get(reinterpret_cast<u16*>(colors->data));
		}
		if (auto n = l->normals) {
			r.get(n);
			check(std::isfinite(n->ambient), "Bad ambient");
			r.get(n->data, n->count * 6);
		}
		if (l->textureCount)
			r.get(l->textures, l->textureCount);
		for (u8 j = 0; j < l->textureCount; ++j) {
			auto& t = l->textures[j];
			r.get(t.coordinates, 4 * t.count);
			r.string(t.paletteName);
			texture(t.palette);
		}
		auto p = r.get(l->primitives);
		if (p->primitiveBank)
			r.get(p->primitiveBank);
		r.get(p->states, p->stateCount);
		for (u16 j = 0; j < p->stateCount; ++j) {
			auto& state = p->states[j];
			if (state.displayListSize)
				r.get(state.displayList, state.displayListSize);
			if (state.id == 1) {
				auto map = (state.value >> 13) & 7;
				check(map < l->textureCount, "Bad texture map");
				check((state.value & 8191) < l->textures[map].palette->numDescriptors, "Bad texture ID");
			}
		}
	}
}

static void actor(ActorLayout* a)
{
	Range r(a);
	check(a->version == 0x7b7960 && a->boneCount, "Bad actor");
	r.string(a->geometryName);
	GEOPalette* geo = nullptr;
	GEOGetPalette(&geo, a->geometryName);
	check(a->skinId == 0xffff || a->skinId < geo->descriptorCount, "Bad skin ID");
	std::set<BoneLayout*> seen;
	std::vector<BoneLayout*> pending{a->root};
	while (!pending.empty()) {
		auto b = r.get(pending.back());
		pending.pop_back();
		check(seen.insert(b).second, "Bone cycle");
		check(b->geometryId == 0xffff || b->geometryId < geo->descriptorCount, "Bad geometry ID");
		if (b->control) {
			auto c = r.get(b->control);
			check(c->type && c->type < 16, "Bad control");
			check(std::isfinite(c->data.transform.translation.x), "Bad translation");
		}
		auto& links = b->branch;
		if (links.Prev)
			r.get(reinterpret_cast<BoneLayout*>(links.Prev));
		if (links.Parent)
			r.get(reinterpret_cast<BoneLayout*>(links.Parent));
		for (Ptr next : {links.Next, links.Children})
			if (next)
				pending.push_back(reinterpret_cast<BoneLayout*>(next));
	}
	check(seen.size() == a->boneCount, "Unreachable bones");
	GEOReleasePalette(&geo);
}

static void animation(ANIMBank* bank)
{
	Range r(bank);
	check(bank->version == 0x7b7960 && bank->sequenceCount, "Bad animation");
	r.get(bank->sequences, bank->sequenceCount);
	size_t tracks = 0, frames = 0;
	for (u16 i = 0; i < bank->sequenceCount; ++i) {
		auto& seq = bank->sequences[i];
		r.string(seq.name);
		tracks += seq.trackCount;
		r.get(seq.tracks, seq.trackCount);
		for (u16 j = 0; j < seq.trackCount; ++j) {
			auto& t = seq.tracks[j];
			check(t.frameCount && std::isfinite(t.duration) && t.duration >= 0, "Bad track");
			frames += t.frameCount;
			r.get(t.frames, t.frameCount);
			float time = 0;
			for (u16 k = 0; k < t.frameCount; ++k) {
				auto& frame = t.frames[k];
				check(frame.time >= time && frame.time <= t.duration, "Bad keyframe time");
				time = frame.time;
				size_t count = t.type == 11 ? 10 : t.type == 3 ? 6 : 3;
				auto values = r.get(reinterpret_cast<u16*>(frame.value), count);
				size_t seqOffset = inputWord(4) + 12 * i;
				size_t trackOffset = inputWord(seqOffset + 4) + 16 * j;
				size_t frameOffset = inputWord(trackOffset + 4) + 12 * k;
				size_t dataOffset = inputWord(frameOffset + 4);
				for (size_t v = 0; v < count; ++v) {
					auto hi = input.at(dataOffset + 2 * v);
					auto lo = input.at(dataOffset + 2 * v + 1);
					check(values[v] == (hi << 8 | lo), "Bad native animation sample");
				}
				if (frame.tangent)
					r.get(reinterpret_cast<s16*>(frame.tangent));
			}
		}
	}
	check(tracks == bank->trackCount && frames == bank->frameCount, "Bad animation totals");
}

void Stream::skip(int count)
{
	while (count--)
		readByte();
}

int Stream::getPos() { return bytesRead; }

struct TestStream : Stream {
	int read(void* dest, int n) override
	{
		check(static_cast<size_t>(bytesRead + n) <= input.size(), "Short stream");
		std::memcpy(dest, input.data() + bytesRead, n);
		bytesRead += n;
		return n;
	}

	int write(void* src, int n) override
	{
		auto bytes = static_cast<u8*>(src);
		input.insert(input.end(), bytes, bytes + n);
		for (int i = 0; i < n; ++i)
			checksum += bytes[i];
		return n;
	}
};

static void save()
{
	input.clear();
	TestStream s;
	char tag[5]{};
	disc::tag(tag, 'hou*');
	check(std::strcmp(tag, "hou*") == 0 && disc::word(&"tr**|hou*"[5]) == 'hou*', "Object type byte order");
	s.writeInt('D005');
	s.writeInt('YMAP');
	s.writeFloat(-1.5f);
	s.writeByte(-128);
	s.writeShort(-250);
	s.writeInt(static_cast<int>(s.getChecksum()));
	const std::vector<u8> expected{'D','0','0','5','Y','M','A','P',0xbf,0xc0,0,0,0x80,0xff,6};
	check(input.size() == expected.size() + 4 && std::equal(expected.begin(), expected.end(), input.begin()), "Save byte order");
	check(s.readInt() == 'D005' && s.readInt() == 'YMAP' && s.readFloat() == -1.5f &&
	      static_cast<u8>(s.readByte()) == 128 && s.readShort() == -250, "Save decode");
	int sum = 0;
	for (u8 byte : expected)
		sum += byte;
	check(s.readInt() == ~sum, "Save checksum");
}

static void mapFile()
{
	TestStream s;
	check(s.readInt() == 'HMAP' && s.readInt() == 256 && s.readInt() == 256, "Bad height map");
	s.skip(256 * 256);
	check(s.readInt() == 'IDEF', "Bad map definitions");
	while (int group = s.readInt()) {
		while (int tag = s.readInt()) {
			int count = 0;
			switch (tag) {
			case 'NAME': case 'MCOL': case 'YROT': case 'COLW': case 'COLH': case 'SHPR': case 'MASS':
				s.readInt();
				break;
			case 'HGHT': case 'BSRC': count = 3; break;
			case 'TEXA': count = 2; break;
			case 'TSRC': count = 1; break;
			case 'BTIM': count = 4; break;
			case 'SCAL': if (group == 'DOSP') count = 16; else s.readInt(); break;
			default: throw std::runtime_error("Unknown map tag");
			}
			while (count--)
				check(std::isfinite(s.readFloat()), "Bad map parameter");
		}
	}
	check(s.readInt() == 'IMAP', "Bad object map");
	while (s.readInt()) {
		int x = s.readInt(), z = s.readInt();
		check(x >= 0 && x < 256 && z >= 0 && z < 256, "Bad spawn point");
	}
	check(s.readInt() == 0 && static_cast<size_t>(s.bytesRead) == input.size(), "Bad map terminator");
}

static void movie(const fs::path& path)
{
	std::ifstream file(path, std::ios::binary);
	auto read = [&](size_t offset, u32* dst, size_t count) {
		file.seekg(offset);
		check(bool(file.read(reinterpret_cast<char*>(dst), count * 4)), "Short THP read");
		disc::decodeWords(dst, count);
	};
	u32 header[12];
	read(0, header, 12);
	check(header[0] == disc::word("THP") && (header[1] == 0x10000 || header[1] == 0x11000), "Bad movie header");
	bool pal = header[1] == 0x11000;
	u32 info[12];
	read(header[8], info, pal ? 12 : 10);
	check(info[0] == 2 && info[1] >> 16 == 1 && info[5] == 640 && info[6] == 480, "Bad components");
	u32 tracks = pal ? info[11] : 1;
	size_t offset = header[10], size = header[6];
	for (u32 i = 0; i < header[5]; ++i) {
		u32 frame[4];
		read(offset, frame, 4);
		check(size <= header[2] && 16 + frame[2] + size_t(tracks) * frame[3] <= size, "Bad frame size");
		if (i + 1 == header[5])
			check(offset == header[11], "Bad final frame offset");
		offset += size;
		size = frame[0];
	}
	check(offset == fs::file_size(path) && offset == header[10] + header[7], "Bad movie size");
}

static void embeddedTexture(DiscFile file)
{
	TEXPalette* palette = nullptr;
	TEXGetPaletteRAM(&palette, file.data, file.size);
	texture(palette, true);
	TEXReleasePalette(&palette);
	check(allocations.empty(), "Leaked RAM palette");
}

static void run(const fs::path& root)
{
	files.clear();
	for (const auto& entry : fs::recursive_directory_iterator(root))
		if (entry.is_regular_file())
			files.emplace(lower(entry.path().generic_string()), entry.path());
	std::map<std::string, int> counts;
	int failures = 0, blanks = 0;
	for (auto& [key, path] : files) {
		directory = path.parent_path();
		auto name = path.filename().string();
		auto ext = lower(path.extension().string());
		try {
			if (ext == ".act") {
				auto a = PCDecodeActor(readFile(path));
				actor(a);
				OSFree(a);
			} else if (ext == ".gpl") {
				GEOPalette* geo = nullptr;
				GEOGetPalette(&geo, name.data());
				geometry(geo);
				GEOPalette* cached = nullptr;
				GEOGetPalette(&cached, name.data());
				check(cached == geo, "Cache miss");
				GEOReleasePalette(&cached);
				GEOReleasePalette(&geo);
			} else if (ext == ".anm") {
				ANIMBank* bank = nullptr;
				ANIMGet(&bank, name.data());
				animation(bank);
				ANIMRelease(&bank);
			} else if (ext == ".tpl" || ext == ".ktp") {
				TEXPalette* palette = nullptr;
				TEXGetPalette(&palette, name.data());
				texture(palette, true);
				if (input.size() == 64) {
					++blanks;
					check(palette->descriptorArray[0].textureHeader->data[0] == 0, "Bad blank texture");
				}
				TEXReleasePalette(&palette);
				embeddedTexture({input.data(), static_cast<u32>(input.size())});
			} else if (ext == ".thp") {
				movie(path);
			} else if (ext == ".bin" && lower(directory.filename().string()) == "maps") {
				readFile(path);
				mapFile();
			} else {
				continue;
			}
			check(allocations.empty(), "Leaked cache allocation");
			++counts[ext];
		} catch (const std::exception& e) {
			std::cerr << path << " " << e.what() << '\n';
			++failures;
			while (!allocations.empty())
				OSFree(allocations.begin()->first);
			CSHInitDisplayCache();
		}
	}
	std::cout << root.parent_path().parent_path().filename().string();
	for (auto& [ext, count] : counts)
		std::cout << "  " << ext << " " << count;
	std::cout << "  header-only " << blanks << "  failed " << failures << '\n';
	bool pal = root.parent_path().parent_path().filename() == "GKDP01";
	const std::map<std::string, int> expected{
	    {".act", 266}, {".anm", 104}, {".bin", 5}, {".gpl", 266},
	    {".ktp", pal ? 3 : 4}, {".thp", 5}, {".tpl", pal ? 1774 : 679}};
	check(!failures && blanks == 1 && counts == expected, "Missing disc files or failed validation");
}

int main(int argc, char** argv)
{
	try {
		CSHInitDisplayCache();
		save();
		std::cout << "Save scalar round trip OK\n";
		fs::path orig = argc > 1 ? argv[1] : DOSHIN_ORIG;
		for (int i = 2; i < argc; ++i) {
			embeddedTexture(readFile(argv[i]));
			std::cout << argv[i] << " OK\n";
		}
		for (auto version : {"GKDP01", "GKDJ01"})
			run(orig / version / "disc" / "files");
	} catch (const std::exception& e) {
		std::cerr << e.what() << '\n';
		return 1;
	}
}
