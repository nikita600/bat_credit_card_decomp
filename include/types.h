#ifndef TYPES_H
#define TYPES_H

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef __UINTPTR_TYPE__ uptr;   /* pointer sized unsigned integer */

#ifndef NULL
#define NULL ((void *)0)
#endif

/* BAT_ORIGINAL_LAYOUT: the build runs on the original game data in place (the PS1 build, see docs/portability.md), so
 * structures and tables must keep the offsets of the original. Ports that import the data (PC today) leave it unset. */
#ifdef PLATFORM_PS1
#define BAT_ORIGINAL_LAYOUT
#endif

/* The original compiler (GCC 2.7) has no always_inline; it inlines these at -O2. */
#if __GNUC__ >= 3
#define BAT_ALWAYS_INLINE static inline __attribute__((always_inline))
#else
#define BAT_ALWAYS_INLINE static inline
#endif

#ifdef BAT_ORIGINAL_LAYOUT
#define BAT_INLINE BAT_ALWAYS_INLINE
#define PORT_ZERO_INIT                          /* the original leaves such locals as they are */
#define ORIG_OFFSET(type, member, off) _Static_assert(__builtin_offsetof(type, member) == (off), #type "." #member)
#define ORIG_SIZE(type, size) _Static_assert(sizeof(type) == (size), "size of " #type)
/* The run time slot pointer kept inside a map file record. */
typedef struct FileSlot *__attribute__((may_alias)) FileSlotInRecord;
#define RECORD_SLOT(rec) (*(FileSlotInRecord *)&(rec)->fileSlot)
#else
#define BAT_INLINE static inline
#define PORT_ZERO_INIT = {0}
#define ORIG_OFFSET(type, member, off) _Static_assert(1, "")
#define ORIG_SIZE(type, size) _Static_assert(1, "")
#endif

/* The address part of an ordering table tag: the GPU packet format keeps 24 bits of the address of the next packet (the platform
 * layer maps them back). This goes away with the renderer interface (docs/pc_port/native_plan.md, N5). */
BAT_INLINE u32 OtAddress(const void *p)
{
    return (u32)(uptr)p & 0xFFFFFF;
}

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

/* Second C name of a function or variable (the symbol of the asm label is the one the linker sees). The PS1 toolchain adds no
 * prefix to C names; some hosts do (mingw32 adds an underscore), so the label gets the same prefix as C names there. */
#ifndef PLATFORM_PC
#define PLAT_LABEL(s)   __asm__(s)
#else
#define PLAT_STR2_(x)   #x
#define PLAT_STR_(x)    PLAT_STR2_(x)
#define PLAT_LABEL(s)   __asm__(PLAT_STR_(__USER_LABEL_PREFIX__) s)
#endif

/* Declaration of a game variable that lives at a fixed place (data of the EXE or of an overlay, state of the game).
 * GVAR(type, name) or GVAR(type, name, [dims]); GVAR_FAR is the same for data outside the gp window (see FAR_DATA).
 * Always an `extern` declaration: in the PS1 image build the variable is in the original image, on a hosted platform it
 * is backed by a typed C object. Names sharing one object use linker aliases. */
#define GVAR(type, name, ...)      extern type name __VA_ARGS__
#define GVAR_FAR(type, name, ...)  extern type name __VA_ARGS__ FAR_DATA

#endif
