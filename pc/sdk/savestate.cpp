#include "pc_platform.h"
#include "audio.h"
#include <aurora/aurora.h>
#include <aurora/state.h>
#include <dolphin/dvd.h>
#include <dolphin/os.h>
#include <SDL3/SDL.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>
#include <xxhash.h>

#ifdef __APPLE__
#include <mach-o/getsect.h>
#include <mach-o/ldsyms.h>
#include <mach-o/loader.h>
#include <dlfcn.h>
#include <malloc/malloc.h>
#include <mach-o/dyld.h>
#include <spawn.h>
extern char** environ;
#elif defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <link.h>
extern "C" {
extern unsigned char __start_dsh_data[] __attribute__((weak));
extern unsigned char __stop_dsh_data[] __attribute__((weak));
extern unsigned char __start_dsh_bss[] __attribute__((weak));
extern unsigned char __stop_dsh_bss[] __attribute__((weak));
}
#endif

namespace {

enum Action { None, Save, Load };
enum : u32 { FormatVersion = 1, ContextMainGame = 1, HeaderSize = 96 };
constexpr u64 RelocatableBase = 1ULL << 44;
#ifdef __APPLE__
constexpr short DisableAslr = 0x0100;
#endif
constexpr char Magic[8] = {'D', 'O', 'S', 'H', 'S', 'T', 'A', 'T'};

struct Span {
	u8* p;
	size_t n;
};

struct Relocation {
	u64 lo, hi, delta;
};

struct Snapshot {
	std::vector<u8> globals;
	std::vector<u8> mem1;
	u64 aramSamples[2]{};
	std::vector<PcAramRegion> aramRegions;
	std::vector<u8> aram;
	AuroraOSState os{};
	std::vector<u8> gx;
	u32 objectIds[2]{};
	std::vector<AuroraDVDOpenFile> files;
	char dvdDir[256]{};
	std::vector<u8> dma;
	u32 retraces = 0;
	s32 locals[3]{};
};

int pending = None;

struct Image {
	std::vector<Span> globals;
	size_t globalSize = 0;
	uintptr_t lo = 0, hi = 0;
	u64 build = 0;
	bool ok = false;
	bool init = false;
};

Image image;

#ifdef _WIN32
u8* peSection(const char* name, size_t* size)
{
	auto* base = reinterpret_cast<u8*>(GetModuleHandleW(nullptr));
	auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
	auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
	IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
	for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
		if (std::strncmp(reinterpret_cast<const char*>(sec[i].Name), name, IMAGE_SIZEOF_SHORT_NAME) == 0) {
			*size = sec[i].Misc.VirtualSize;
			return base + sec[i].VirtualAddress;
		}
	}
	*size = 0;
	return nullptr;
}
#elif !defined(__APPLE__)
struct PhdrScan {
	uintptr_t lo = UINTPTR_MAX, hi = 0;
	const u8* code = nullptr;
	size_t codeSize = 0;
};

int scanPhdrs(dl_phdr_info* info, size_t, void* data)
{
	auto* scan = static_cast<PhdrScan*>(data);
	for (int i = 0; i < info->dlpi_phnum; ++i) {
		const auto& ph = info->dlpi_phdr[i];
		if (ph.p_type != PT_LOAD)
			continue;
		uintptr_t a = info->dlpi_addr + ph.p_vaddr;
		scan->lo = a < scan->lo ? a : scan->lo;
		scan->hi = a + ph.p_memsz > scan->hi ? a + ph.p_memsz : scan->hi;
		if ((ph.p_flags & PF_X) && !scan->code) {
			scan->code = reinterpret_cast<const u8*>(a);
			scan->codeSize = ph.p_filesz;
		}
	}
	return 1;
}
#endif

void addGlobals(u8* p, size_t n, const u8* holeLo, const u8* holeHi)
{
	if (!p || !n)
		return;
	u8* end = p + n;
	if (holeLo < end && holeHi > p) {
		if (holeLo > p)
			image.globals.push_back({p, static_cast<size_t>(holeLo - p)});
		if (holeHi < end)
			image.globals.push_back({const_cast<u8*>(holeHi), static_cast<size_t>(end - holeHi)});
	} else {
		image.globals.push_back({p, n});
	}
}

bool initImage()
{
	if (image.init)
		return image.ok;
	image.init = true;
	u8 *data = nullptr, *bss = nullptr;
	size_t dataSize = 0, bssSize = 0;
	const u8* code = nullptr;
	size_t codeSize = 0;
#ifdef __APPLE__
	unsigned long d = 0, b = 0, c = 0;
	data = getsectiondata(&_mh_execute_header, "__DATA", "__dsh_data", &d);
	bss = getsectiondata(&_mh_execute_header, "__DATA", "__dsh_bss", &b);
	code = getsectiondata(&_mh_execute_header, "__TEXT", "__text", &c);
	dataSize = d;
	bssSize = b;
	codeSize = c;
	const auto* mh = &_mh_execute_header;
	const auto* lc = reinterpret_cast<const load_command*>(mh + 1);
	uintptr_t slide = 0, lo = UINTPTR_MAX, hi = 0;
	for (u32 i = 0; i < mh->ncmds; ++i) {
		if (lc->cmd == LC_SEGMENT_64) {
			const auto* seg = reinterpret_cast<const segment_command_64*>(lc);
			if (std::strcmp(seg->segname, "__TEXT") == 0)
				slide = reinterpret_cast<uintptr_t>(mh) - seg->vmaddr;
		}
		lc = reinterpret_cast<const load_command*>(reinterpret_cast<const u8*>(lc) + lc->cmdsize);
	}
	lc = reinterpret_cast<const load_command*>(mh + 1);
	for (u32 i = 0; i < mh->ncmds; ++i) {
		if (lc->cmd == LC_SEGMENT_64) {
			const auto* seg = reinterpret_cast<const segment_command_64*>(lc);
			if (seg->initprot != 0 && seg->vmsize != 0) {
				uintptr_t a = seg->vmaddr + slide;
				lo = a < lo ? a : lo;
				hi = a + seg->vmsize > hi ? a + seg->vmsize : hi;
			}
		}
		lc = reinterpret_cast<const load_command*>(reinterpret_cast<const u8*>(lc) + lc->cmdsize);
	}
	image.lo = lo;
	image.hi = hi;
#elif defined(_WIN32)
	data = peSection(".dshdata", &dataSize);
	bss = peSection(".dshbss", &bssSize);
	code = peSection(".text", &codeSize);
	auto* base = reinterpret_cast<u8*>(GetModuleHandleW(nullptr));
	auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
	image.lo = reinterpret_cast<uintptr_t>(base);
	image.hi = image.lo + nt->OptionalHeader.SizeOfImage;
#else
	if (__start_dsh_data && __stop_dsh_data) {
		data = __start_dsh_data;
		dataSize = static_cast<size_t>(__stop_dsh_data - __start_dsh_data);
	}
	if (__start_dsh_bss && __stop_dsh_bss) {
		bss = __start_dsh_bss;
		bssSize = static_cast<size_t>(__stop_dsh_bss - __start_dsh_bss);
	}
	PhdrScan scan;
	dl_iterate_phdr(scanPhdrs, &scan);
	image.lo = scan.lo;
	image.hi = scan.hi;
	code = scan.code;
	codeSize = scan.codeSize;
#endif
	if (!data || !bss || !dataSize || !bssSize || !code || image.lo >= image.hi) {
		std::fprintf(stderr, "Savestate: this build has no separate game memory sections\n");
		return false;
	}
	size_t aramSize;
	const u8* aram = pcAramMemory(&aramSize);
	addGlobals(data, dataSize, aram, aram + aramSize);
	addGlobals(bss, bssSize, aram, aram + aramSize);
	for (const auto& span : image.globals)
		image.globalSize += span.n;
	image.build = XXH3_64bits(code, codeSize);
	image.ok = true;
	return true;
}

u8* mem1Base() { return reinterpret_cast<u8*>(OSBaseAddress); }

bool inGameMemory(const void* p)
{
	auto a = reinterpret_cast<uintptr_t>(p);
	auto m = reinterpret_cast<uintptr_t>(mem1Base());
	if (a >= m && a < m + MEM1_DEFAULT_SIZE)
		return true;
	for (const auto& span : image.globals)
		if (a >= reinterpret_cast<uintptr_t>(span.p) && a < reinterpret_cast<uintptr_t>(span.p) + span.n)
			return true;
	return false;
}

void capture(Snapshot& s, int* fastForward, bool* checkedSave, int* cooldown)
{
	pcAudioLock();
	aurora_dvd_wait_idle();
	s.globals.resize(image.globalSize);
	size_t pos = 0;
	for (const auto& span : image.globals) {
		std::memcpy(s.globals.data() + pos, span.p, span.n);
		pos += span.n;
	}
	s.mem1.assign(mem1Base(), mem1Base() + MEM1_DEFAULT_SIZE);
	size_t aramSize;
	u8* aram = pcAramMemory(&aramSize);
	s.aramSamples[0] = pcAramSamples();
	s.aramSamples[1] = XXH3_64bits(aram, pcAramSamples());
	s.aramRegions.resize(pcAramStreams(nullptr, 0));
	pcAramStreams(s.aramRegions.data(), s.aramRegions.size());
	s.aram.clear();
	for (const auto& r : s.aramRegions)
		s.aram.insert(s.aram.end(), aram + r.offset, aram + r.offset + r.size);
	size_t dmaSize;
	auto* dma = static_cast<u8*>(pcAudioDmaState(&dmaSize));
	s.dma.assign(dma, dma + dmaSize);
	aurora_os_get_state(&s.os);
	s.gx.resize(aurora_gx_shadow_size());
	aurora_gx_get_shadow(s.gx.data());
	aurora_gx_get_object_ids(&s.objectIds[0], &s.objectIds[1]);
	s.files.resize(aurora_dvd_open_files(nullptr, 0));
	s.files.resize(aurora_dvd_open_files(s.files.data(), s.files.size()));
	std::memset(s.dvdDir, 0, sizeof(s.dvdDir));
	DVDGetCurrentDir(s.dvdDir, sizeof(s.dvdDir));
	s.retraces = doshin_get_retraces();
	s.locals[0] = *fastForward;
	s.locals[1] = *checkedSave;
	s.locals[2] = *cooldown;
	pcAudioUnlock();
}

bool apply(const Snapshot& s, int* fastForward, bool* checkedSave, int* cooldown)
{
	pcAudioLock();
	aurora_dvd_wait_idle();
	aurora_gx_reset_objects(s.objectIds[0], s.objectIds[1]);
	aurora_dvd_close_open_files();
	size_t pos = 0;
	for (const auto& span : image.globals) {
		std::memcpy(span.p, s.globals.data() + pos, span.n);
		pos += span.n;
	}
	std::memcpy(mem1Base(), s.mem1.data(), MEM1_DEFAULT_SIZE);
	size_t aramSize;
	u8* aram = pcAramMemory(&aramSize);
	pos = 0;
	for (const auto& r : s.aramRegions) {
		std::memcpy(aram + r.offset, s.aram.data() + pos, r.size);
		pos += r.size;
	}
	size_t dmaSize;
	std::memcpy(pcAudioDmaState(&dmaSize), s.dma.data(), s.dma.size());
	aurora_os_set_state(&s.os);
	aurora_gx_set_shadow(s.gx.data());
	DVDChangeDir(s.dvdDir);
	bool ok = true;
	for (const auto& f : s.files) {
		if (!aurora_dvd_reopen_file(f.fileInfo, static_cast<s32>(f.entryNum))) {
			std::fprintf(stderr, "Savestate: could not reopen disc file %lld\n", static_cast<long long>(f.entryNum));
			ok = false;
		}
	}
	doshin_set_retraces(s.retraces);
	*fastForward = s.locals[0];
	*checkedSave = s.locals[1] != 0;
	*cooldown = s.locals[2];
	pcAudioUnlock();
	return ok;
}

void put(std::vector<u8>& out, const void* p, size_t n)
{
	const auto* b = static_cast<const u8*>(p);
	out.insert(out.end(), b, b + n);
}

template <typename T>
void putValue(std::vector<u8>& out, const T& value)
{
	put(out, &value, sizeof(value));
}

void putChunk(std::vector<u8>& out, u32 tag, const void* p, size_t n)
{
	putValue(out, tag);
	putValue(out, static_cast<u64>(n));
	put(out, p, n);
}

constexpr u32 tag(const char (&s)[5])
{
	return u32(u8(s[0])) | u32(u8(s[1])) << 8 | u32(u8(s[2])) << 16 | u32(u8(s[3])) << 24;
}

std::vector<u8> serialize(const Snapshot& s)
{
	std::vector<u8> out;
	out.reserve(s.globals.size() + s.mem1.size() + s.aram.size() + 65536);
	putChunk(out, tag("GLOB"), s.globals.data(), s.globals.size());
	putChunk(out, tag("MEM1"), s.mem1.data(), s.mem1.size());
	putChunk(out, tag("ARMS"), s.aramSamples, sizeof(s.aramSamples));
	putChunk(out, tag("ARMR"), s.aramRegions.data(), s.aramRegions.size() * sizeof(PcAramRegion));
	putChunk(out, tag("ARMB"), s.aram.data(), s.aram.size());
	putChunk(out, tag("OSST"), &s.os, sizeof(s.os));
	putChunk(out, tag("GXSH"), s.gx.data(), s.gx.size());
	putChunk(out, tag("GXID"), s.objectIds, sizeof(s.objectIds));
	putChunk(out, tag("DVDF"), s.files.data(), s.files.size() * sizeof(AuroraDVDOpenFile));
	putChunk(out, tag("DVDD"), s.dvdDir, sizeof(s.dvdDir));
	putChunk(out, tag("DMA "), s.dma.data(), s.dma.size());
	putChunk(out, tag("VIRC"), &s.retraces, sizeof(s.retraces));
	putChunk(out, tag("LOCL"), s.locals, sizeof(s.locals));
	return out;
}

struct Reader {
	const u8* p;
	size_t n;
	bool ok = true;

	const u8* chunk(u32 expected, size_t* size)
	{
		u32 t;
		u64 len;
		if (!ok || n < 12) {
			ok = false;
			return nullptr;
		}
		std::memcpy(&t, p, 4);
		std::memcpy(&len, p + 4, 8);
		p += 12;
		n -= 12;
		if (t != expected || len > n) {
			ok = false;
			return nullptr;
		}
		const u8* data = p;
		p += len;
		n -= static_cast<size_t>(len);
		*size = static_cast<size_t>(len);
		return data;
	}

	template <typename T>
	void vec(u32 t, std::vector<T>& out)
	{
		size_t size;
		const u8* data = chunk(t, &size);
		if (!ok || size % sizeof(T)) {
			ok = false;
			return;
		}
		out.resize(size / sizeof(T));
		if (size)
			std::memcpy(out.data(), data, size);
	}

	void fixed(u32 t, void* out, size_t expected)
	{
		size_t size;
		const u8* data = chunk(t, &size);
		if (!ok || size != expected) {
			ok = false;
			return;
		}
		std::memcpy(out, data, size);
	}
};

bool deserialize(const u8* p, size_t n, Snapshot& s)
{
	Reader r{p, n};
	r.vec(tag("GLOB"), s.globals);
	r.vec(tag("MEM1"), s.mem1);
	r.fixed(tag("ARMS"), s.aramSamples, sizeof(s.aramSamples));
	r.vec(tag("ARMR"), s.aramRegions);
	r.vec(tag("ARMB"), s.aram);
	r.fixed(tag("OSST"), &s.os, sizeof(s.os));
	r.vec(tag("GXSH"), s.gx);
	r.fixed(tag("GXID"), s.objectIds, sizeof(s.objectIds));
	r.vec(tag("DVDF"), s.files);
	r.fixed(tag("DVDD"), s.dvdDir, sizeof(s.dvdDir));
	r.vec(tag("DMA "), s.dma);
	r.fixed(tag("VIRC"), &s.retraces, sizeof(s.retraces));
	r.fixed(tag("LOCL"), s.locals, sizeof(s.locals));
	return r.ok && r.n == 0;
}

const char* validate(const Snapshot& s)
{
	size_t dmaSize, aramSize;
	pcAudioDmaState(&dmaSize);
	if (s.globals.size() != image.globalSize || s.mem1.size() != MEM1_DEFAULT_SIZE ||
	    s.gx.size() != aurora_gx_shadow_size() || s.dma.size() != dmaSize)
		return "it does not match this build's memory layout";
	u8* aram = pcAramMemory(&aramSize);
	if (s.aramSamples[0] != pcAramSamples() || s.aramSamples[1] != XXH3_64bits(aram, pcAramSamples()))
		return "its sound samples differ from the loaded ones";
	size_t total = 0;
	for (const auto& r : s.aramRegions) {
		if (r.offset > aramSize || r.size > aramSize - r.offset)
			return "its audio memory is out of range";
		total += r.size;
	}
	if (total != s.aram.size())
		return "its audio memory is damaged";
	if (s.dvdDir[sizeof(s.dvdDir) - 1] != 0)
		return "its disc directory is damaged";
	for (const auto& f : s.files)
		if (!inGameMemory(f.fileInfo))
			return "it has a disc file outside game memory";
	return nullptr;
}

void relocate(u8* p, size_t n, const Relocation* r, int count)
{
	for (size_t i = 0; i + 8 <= n; i += 8) {
		u64 w;
		std::memcpy(&w, p + i, 8);
		for (int k = 0; k < count; ++k) {
			if (w >= r[k].lo && w < r[k].hi) {
				w += r[k].delta;
				std::memcpy(p + i, &w, 8);
				break;
			}
		}
	}
}

void relocate(Snapshot& s, const Relocation* r, int count)
{
	relocate(s.globals.data(), s.globals.size(), r, count);
	relocate(s.mem1.data(), s.mem1.size(), r, count);
	relocate(reinterpret_cast<u8*>(&s.os), sizeof(s.os), r, count);
	relocate(reinterpret_cast<u8*>(s.files.data()), s.files.size() * sizeof(AuroraDVDOpenFile), r, count);
	relocate(s.dma.data(), s.dma.size(), r, count);
}

void statePath(char* path, size_t size)
{
	const char* user = SDL_getenv("DOSHIN_USER_PATH");
	char* pref = user ? nullptr : SDL_GetPrefPath(nullptr, "Doshin the Giant");
	SDL_snprintf(path, size, "%sstate-" DOSHIN_VERSION ".dstate", user ? user : pref ? pref : "");
	SDL_free(pref);
}

struct Header {
	char magic[8];
	u32 format;
	u32 context;
	char version[8];
	u64 build;
	u64 imageLo;
	u64 imageHi;
	u64 mem1;
	u64 mem1Size;
	u64 payload;
	u64 checksum;
	u32 reserved[4];
};
static_assert(sizeof(Header) == HeaderSize);

bool writeState(const Snapshot& s, const char* path)
{
	std::vector<u8> payload = serialize(s);
	Header h{};
	std::memcpy(h.magic, Magic, sizeof(Magic));
	h.format = FormatVersion;
	h.context = ContextMainGame;
	std::strncpy(h.version, DOSHIN_VERSION, sizeof(h.version));
	h.build = image.build;
	h.imageLo = image.lo;
	h.imageHi = image.hi;
	h.mem1 = reinterpret_cast<uintptr_t>(mem1Base());
	h.mem1Size = MEM1_DEFAULT_SIZE;
	h.payload = payload.size();
	h.checksum = XXH3_64bits(payload.data(), payload.size());
	char tmp[4096];
	SDL_snprintf(tmp, sizeof(tmp), "%s.tmp", path);
	SDL_IOStream* io = SDL_IOFromFile(tmp, "wb");
	bool ok = io && SDL_WriteIO(io, &h, sizeof(h)) == sizeof(h) &&
	          SDL_WriteIO(io, payload.data(), payload.size()) == payload.size();
	if (io && !SDL_CloseIO(io))
		ok = false;
	if (ok)
		ok = SDL_RenamePath(tmp, path);
	if (!ok) {
		std::fprintf(stderr, "Savestate: could not write %s: %s\n", path, SDL_GetError());
		SDL_RemovePath(tmp);
	}
	return ok;
}

const char* readState(const char* path, Snapshot& s)
{
	size_t size = 0;
	auto* data = static_cast<u8*>(SDL_LoadFile(path, &size));
	if (!data)
		return "there is no state file";
	const char* error = nullptr;
	Header h;
	if (size < sizeof(h)) {
		error = "the file is not a state";
	} else {
		std::memcpy(&h, data, sizeof(h));
		char version[sizeof(h.version)]{};
		std::strncpy(version, DOSHIN_VERSION, sizeof(version));
		if (std::memcmp(h.magic, Magic, sizeof(Magic)) != 0)
			error = "the file is not a state";
		else if (h.format != FormatVersion)
			error = "it has an unsupported format version";
		else if (std::memcmp(h.version, version, sizeof(version)) != 0)
			error = "it is from another game version";
		else if (h.build != image.build)
			error = "it was saved by a different build";
		else if (h.context != ContextMainGame)
			error = "it was not saved during gameplay";
		else if (h.mem1Size != MEM1_DEFAULT_SIZE || h.imageHi - h.imageLo != image.hi - image.lo)
			error = "it does not match this build's memory layout";
		else if (h.payload != size - sizeof(h) || XXH3_64bits(data + sizeof(h), size - sizeof(h)) != h.checksum)
			error = "the file is damaged";
		else if (!deserialize(data + sizeof(h), size - sizeof(h), s))
			error = "the file is damaged";
	}
	SDL_free(data);
	if (error)
		return error;
	Relocation r[2];
	int count = 0;
	auto mem1 = reinterpret_cast<uintptr_t>(mem1Base());
	if ((h.imageLo != image.lo && h.imageLo < RelocatableBase) || (h.mem1 != mem1 && h.mem1 < RelocatableBase))
		return "it was saved at memory addresses this process cannot relocate safely";
	if (h.imageLo != image.lo)
		r[count++] = {h.imageLo, h.imageHi, image.lo - h.imageLo};
	if (h.mem1 != mem1)
		r[count++] = {h.mem1, h.mem1 + h.mem1Size, mem1 - h.mem1};
	if (count) {
		relocate(s, r, count);
		std::fprintf(stderr, "Savestate: moved pointers (image %+lld, MEM1 %+lld)\n",
		             static_cast<long long>(image.lo - h.imageLo), static_cast<long long>(mem1 - h.mem1));
	}
	return validate(s);
}

#ifdef __APPLE__
void audit()
{
	std::vector<AuroraDVDOpenFile> files(aurora_dvd_open_files(nullptr, 0));
	files.resize(aurora_dvd_open_files(files.data(), files.size()));
	int reported = 0;
	auto scan = [&](const char* where, const u8* p, size_t n) {
		for (size_t i = 0; i + 8 <= n; i += 8) {
			u64 w;
			std::memcpy(&w, p + i, 8);
			auto* target = reinterpret_cast<void*>(w);
			if (w < 0x100000000ULL || w >= 0x800000000000ULL || (w >= image.lo && w < image.hi) ||
			    (w >= OSBaseAddress && w < OSBaseAddress + MEM1_DEFAULT_SIZE))
				continue;
			bool handle = false;
			for (const auto& f : files)
				handle |= p + i == reinterpret_cast<const u8*>(&static_cast<DVDFileInfo*>(f.fileInfo)->auroraHandle);
			Dl_info info{};
			const char* kind = nullptr;
			if (handle)
				continue;
			if (malloc_zone_from_ptr(target))
				kind = "host heap";
			else if (dladdr(target, &info) && info.dli_fbase != &_mh_execute_header)
				kind = info.dli_fname;
			if (!kind || ++reported > 40)
				continue;
			Dl_info owner{};
			dladdr(p + i, &owner);
			std::fprintf(stderr, "Savestate audit: %s %p (%s) -> %p %s\n", where, static_cast<const void*>(p + i),
			             owner.dli_sname ? owner.dli_sname : "?", target, kind);
		}
	};
	for (const auto& span : image.globals)
		scan("global", span.p, span.n);
	scan("MEM1", mem1Base(), MEM1_DEFAULT_SIZE);
	std::fprintf(stderr, "Savestate audit: %d pointers outside game memory\n", reported);
}
#endif

void save(int* fastForward, bool* checkedSave, int* cooldown)
{
#ifdef __APPLE__
	if (SDL_getenv("DOSHIN_STATE_AUDIT"))
		audit();
#endif
	char path[4096];
	statePath(path, sizeof(path));
	Uint64 start = SDL_GetTicksNS();
	Snapshot s;
	capture(s, fastForward, checkedSave, cooldown);
	if (const char* error = validate(s)) {
		std::fprintf(stderr, "Savestate: not saved, %s\n", error);
		return;
	}
	if (writeState(s, path))
		std::fprintf(stderr, "Savestate: saved %s (%.1f ms)\n", path, (SDL_GetTicksNS() - start) / 1e6);
}

void load(int* fastForward, bool* checkedSave, int* cooldown)
{
	char path[4096];
	statePath(path, sizeof(path));
	Uint64 start = SDL_GetTicksNS();
	Snapshot s;
	if (const char* error = readState(path, s)) {
		std::fprintf(stderr, "Savestate: not loaded, %s\n", error);
		return;
	}
	Snapshot backup;
	capture(backup, fastForward, checkedSave, cooldown);
	if (!apply(s, fastForward, checkedSave, cooldown)) {
		std::fprintf(stderr, "Savestate: load failed, restoring the running game\n");
		if (!apply(backup, fastForward, checkedSave, cooldown)) {
			std::fprintf(stderr, "Savestate: could not restore the running game\n");
			std::abort();
		}
		return;
	}
	doshin_debug_state_loaded();
	std::fprintf(stderr, "Savestate: loaded %s (%.1f ms)\n", path, (SDL_GetTicksNS() - start) / 1e6);
}

void* audioAlloc(size_t size)
{
	void* p = OSAlloc(static_cast<u32>(size ? size : 1));
	return p ? std::memset(p, 0, size) : nullptr;
}

void audioFree(void* p) { OSFree(p); }

}

void doshin_state_fixed_image(char** argv)
{
#ifdef __APPLE__
	if (std::getenv("DOSHIN_FIXED_IMAGE"))
		return;
	char path[4096];
	uint32_t size = sizeof(path);
	if (_NSGetExecutablePath(path, &size) != 0)
		return;
	setenv("DOSHIN_FIXED_IMAGE", "1", 1);
	posix_spawnattr_t attr;
	if (posix_spawnattr_init(&attr) != 0)
		return;
	if (posix_spawnattr_setflags(&attr, DisableAslr | POSIX_SPAWN_SETEXEC) == 0) {
		pid_t pid;
		posix_spawn(&pid, path, nullptr, &attr, argv, environ);
	}
	posix_spawnattr_destroy(&attr);
#else
	(void)argv;
#endif
}

void doshin_state_init()
{
	pcAudioSetAllocator(audioAlloc, audioFree);
}

void doshin_state_request(int action)
{
	pending = action;
}

void doshin_state_frame()
{
	if (pending != None) {
		std::fprintf(stderr, "Savestate: %s is only available during gameplay\n", pending == Save ? "saving" : "loading");
		pending = None;
	}
}

void doshin_state_point(int* fastForward, bool* checkedSave, int* cooldown)
{
	int action = pending;
	pending = None;
	if (action == None)
		return;
	if (!initImage()) {
		std::fprintf(stderr, "Savestate: not supported by this build\n");
		return;
	}
	if (action == Save)
		save(fastForward, checkedSave, cooldown);
	else
		load(fastForward, checkedSave, cooldown);
}
