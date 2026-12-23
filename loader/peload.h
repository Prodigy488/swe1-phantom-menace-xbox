#pragma once
#include <stdint.h>
#include <stddef.h>
// Native (no emulation) loader for a 32-bit Win32 PE on the Xbox CPU.
typedef struct {
  uint32_t base, size, entry;
  uint32_t importCount;
} PeImage;
typedef void (*PeLog)(const char* fmt, ...);
// Returns 0 on success, negative on error (message already logged).
int PeLoad(const char* path, PeImage* out, PeLog log);
// Runs entry point until the guest calls its first imported function
// (or returns). Logs the import name that was called.
int PeRunToFirstImport(PeImage* img, PeLog log);
