/* Functions defined in src/reimpl/core/memory.c. */
#ifndef CORE_MEMORY_H
#define CORE_MEMORY_H

#include "game.h"

u16 SetMemoryFlags(int a);
void SetMemoryLimits(int a, int b, int c);
void *AllocMemory(u32 size);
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
