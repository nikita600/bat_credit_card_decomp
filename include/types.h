#ifndef TYPES_H
#define TYPES_H

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

#ifndef NULL
#define NULL ((void *)0)
#endif

/* PS1 GTE fixed point, same convention as PsyQ libgte.h: 1.0 = ONE (20.12 format),
 * angles are 12-bit with ANGLE_FULL = 360 degrees. */
#ifndef ONE
#define ONE 4096
#endif
#define ANGLE_FULL 4096
#define ANGLE_QUARTER (ANGLE_FULL / 4)

/* A variable that lies outside the gp window (0x80061D58-0x80071D57 for gp = 0x80069D58), e.g. the data of an
 * overlay: an explicit section keeps GCC from addressing it relative to gp as small data (-G8). */
#ifndef PLATFORM_PC
#define FAR_DATA __attribute__((section(".data")))
#else
#define FAR_DATA   /* no gp window on a host: ordinary globals */
#endif

#endif
