// Host (x86) stand-in for libnds' <nds/ndstypes.h>, so the DS sources the
// harnesses fuzz compile unmodified on Linux.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
typedef volatile u8 vu8; typedef volatile u16 vu16; typedef volatile u32 vu32;
#define ITCM_CODE
#define DTCM_DATA
#define DTCM_BSS
#define BIT(n) (1u<<(n))
