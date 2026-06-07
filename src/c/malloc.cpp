extern "C" {
#include <pebble.h>
}

#include <new>

#include "debug.h"

#if 0
#define MALLOC_LOG(...) DEBUG_LOG(__VA_ARGS__)
#else
#define MALLOC_LOG(...)
#endif

void* operator new(std::size_t count) {
  void* p = malloc(count);
  MALLOC_LOG("malloc %d 0x%08x", count, p);
  return p;
}
void* operator new[](std::size_t count) {
  void* p = malloc(count);
  MALLOC_LOG("malloc %d 0x%08x", count, p);
  return p;
}
void operator delete(void* ptr) {
  MALLOC_LOG("free 0x%08x", ptr);
  free(ptr);
}
void operator delete(void* ptr, size_t) {
  MALLOC_LOG("free 0x%08x", ptr);
  free(ptr);
}
void operator delete[](void* ptr) {
  MALLOC_LOG("free 0x%08x", ptr);
  free(ptr);
}
void operator delete[](void* ptr, size_t) {
  MALLOC_LOG("free 0x%08x", ptr);
  free(ptr);
}
