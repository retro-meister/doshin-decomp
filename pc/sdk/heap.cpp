#include "pc_heap.hpp"
#include <aurora/aurora.h>
#include <dolphin/os/OSAlloc.h>
#include <cstring>

void* doshin_alloc(std::size_t size)
{
	if (size > MEM1_DEFAULT_SIZE)
		throw std::bad_alloc();
	void* ptr = OSAlloc(static_cast<u32>(size ? size : 1));
	if (!ptr)
		throw std::bad_alloc();
	return std::memset(ptr, 0, size);
}

void doshin_free(void* ptr)
{
	OSFree(ptr);
}
