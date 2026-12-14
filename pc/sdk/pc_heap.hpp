#ifndef DOSHIN_PC_HEAP_HPP
#define DOSHIN_PC_HEAP_HPP

#include <cstddef>
#include <cstdint>
#include <new>
#include <type_traits>

void* doshin_alloc(std::size_t size);
void doshin_free(void* ptr);

#define DOSHIN_HEAP_OBJECT \
	static void* operator new(std::size_t size) { return doshin_alloc(size); } \
	static void operator delete(void* ptr) noexcept { doshin_free(ptr); }

template <typename T>
T* doshin_array(std::size_t count)
{
	static_assert(std::is_trivially_destructible_v<T>);
	if (count > UINT32_MAX / sizeof(T))
		throw std::bad_array_new_length();
	return ::new (doshin_alloc(count * sizeof(T))) T[count];
}

#endif
