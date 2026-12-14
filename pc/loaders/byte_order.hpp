#ifndef DOSHIN_BYTE_ORDER_HPP
#define DOSHIN_BYTE_ORDER_HPP

#include <cstdint>
#include <cstring>

namespace disc {

inline std::uint32_t word(const void* bytes)
{
	auto p = static_cast<const unsigned char*>(bytes);
	return (std::uint32_t(p[0]) << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

inline void tag(char* dst, std::uint32_t value)
{
	for (int i = 0; i < 4; ++i)
		dst[i] = static_cast<char>(value >> (24 - i * 8));
}

inline void decodeWords(void* bytes, std::size_t count)
{
	auto p = static_cast<unsigned char*>(bytes);
	for (std::size_t i = 0; i < count; ++i, p += 4) {
		auto value = word(p);
		std::memcpy(p, &value, 4);
	}
}

}

#endif
