/* Functions defined in src/reimpl/core/memory.c. */
#ifndef CORE_MEMORY_H
#define CORE_MEMORY_H

#include "game.h"

GVAR(u16, MemoryDebugFlags);
GVAR(u16, MemorySerial);
GVAR(u32, MemoryMinSize);
GVAR(u32, MemoryMaxSize);
GVAR(u32, MemoryExcludedSize);
GVAR(const u32, DefaultHeapParams, []);   /* 6 words, see SetDefaultHeapParams */
GVAR(char, FreeLargestFormat, []);
GVAR(char, UsedLargestFormat, []);
GVAR(char, FreeLargestLineFormat, []);
GVAR(char, UsedLargestLineFormat, []);
GVAR(char, TrappedMemorySizeFormat, []);
GVAR(char, NoMemoryForBlockFormat, []);
GVAR(char, HeapDumpSeparator, []);
GVAR(char, HeapFreeBlockFormat, []);
GVAR(char, HeapUsedBlockFormat, []);
GVAR(char, HeapDumpNewline, []);

u16 SetMemoryFlags(int a);
void InitMemoryHeap(u8 *area, int size);
void SetMemoryLimits(int a, int b, int c);
void *AllocMemory(u32 size);
#ifdef BAT_ORIGINAL_LAYOUT
#define AllocAlignedMemory(size) AllocMemory(size)
#define FreeAlignedMemory(storage) FreeMemory(storage)
#else
void *AllocAlignedMemory(u32 size);
void FreeAlignedMemory(void *storage);
#endif
void MergeFreeBlocks(void);
void FreeMemory(void *ptr);
void DumpHeap(void);
void GetMemoryStats(int *freeMax, int *usedMax, int *freeCount, int *usedCount);
void ShowMemoryInfo(void);
void PrintMemoryStats(void);
u16 NextMemorySerial(void);
void FreeAgedBlocks(u32 a);
void SetDefaultHeapParams(void);

#endif
