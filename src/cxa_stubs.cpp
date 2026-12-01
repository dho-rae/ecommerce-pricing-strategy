// Only used in the WebAssembly build.
//
// The WebAssembly C++ library is built without exception support, but parts
// of it still refer to the functions that throw (for example when memory runs
// out). The pricing code never throws, so these stubs just stop the program
// if the library ever tries to.

#include <cstdlib>

extern "C" {
void* __cxa_allocate_exception(unsigned long) { std::abort(); }
void __cxa_throw(void*, void*, void (*)(void*)) { std::abort(); }
}
