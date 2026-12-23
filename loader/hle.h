#pragma once
#include <stdint.h>
typedef uint32_t (*HleFn)(uint32_t* a);   // a[0..] = stdcall args
typedef struct { const char* dll; const char* name; int nargs; HleFn fn; } HleEntry;
const HleEntry* HleFind(const char* dll, const char* name);
