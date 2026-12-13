#pragma exceptions on

#include <new>

namespace std {
void __throw_bad_alloc() { throw bad_alloc(); }
} // namespace std
