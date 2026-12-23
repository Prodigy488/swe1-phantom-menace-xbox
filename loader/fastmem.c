// The toolkit's prebuilt memcpy/memset/memmove are unoptimized byte loops (about a dozen cycles a byte). The game's depth
// locks alone copy ~900 KB twice a frame, which cost most of the frame on the console. These definitions replace them.
#include <stddef.h>
#include <stdint.h>

void* memcpy(void* dst, const void* src, size_t n) {
  void* d = dst; size_t words = n >> 2, tail = n & 3;
  __asm__ volatile("rep movsl\n\tmovl %3, %%ecx\n\trep movsb" : "+D"(d), "+S"(src), "+c"(words) : "r"(tail) : "memory");
  return dst;
}

void* memset(void* dst, int c, size_t n) {
  void* d = dst; size_t words = n >> 2, tail = n & 3; uint32_t v = (uint8_t)c * 0x01010101u;
  __asm__ volatile("rep stosl\n\tmovl %3, %%ecx\n\trep stosb" : "+D"(d), "+c"(words) : "a"(v), "r"(tail) : "memory");
  return dst;
}

void* memmove(void* dst, const void* src, size_t n) {
  if ((uintptr_t)dst - (uintptr_t)src >= n) return memcpy(dst, src, n);   // no harmful overlap: copy forwards
  unsigned char* d = (unsigned char*)dst + n; const unsigned char* s = (const unsigned char*)src + n;
  while (n--) { *--d = *--s; __asm__ volatile("" ::: "memory"); }       // the barrier stops the compiler calling memmove here
  return dst;
}
