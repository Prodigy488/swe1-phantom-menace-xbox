// Shim replacing OpenSWE1R's emulation.h: guest memory is host memory on Xbox (identity mapped).
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#define API(x) API__ ## x
typedef uint32_t Address;
typedef uint32_t Size;
static inline void* Memory(uint32_t address) { return (void*)(uintptr_t)address; }
static inline Address Allocate(Size size) { return (Address)(uintptr_t)calloc(1, size ? size : 1); }
static inline void Free(Address address) { free((void*)(uintptr_t)address); }
