#ifndef TYPES_H
#define TYPES_H

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef __UINTPTR_TYPE__ uptr;   /* pointer-sized unsigned integer: u32 on the PS1; casts pointer <-> u32 go through it (docs/pc_port/pc_port_plan.md, step 3) */

/* ---- P32: a pointer stored in game data (struct member, game variable) ----
 * The PS1 data layouts have 4 byte pointers. P32(T) is `T *` where pointers are 4 bytes (PS1, 32 bit host). On a 64 bit host (PTR32_HANDLES)
 * it is a 4 byte handle: the offset of the object in the game memory window, 0 = NULL (platform/pc/src/runtime/ram.c), wrapped in a struct so that a use
 * without P32_GET / P32_SET is a compile error, never a silent truncation. Every T used needs `P32_DEFINE(T);` once, after T is declared.
 *   P32_GET(x)      the pointer (rvalue)            P32_SET(x, p)   store a pointer (expression)
 *   P32_IS_NULL(x)  x is NULL                       P32_PTR(T, v)   the pointer for a raw u32 value v (an address read from a file)
 */
#ifdef PTR32_HANDLES
#define P32_DEFINE(T)       typedef struct __attribute__((packed, aligned(4))) { \
    u32 h; \
    T *tp[0]; \
} P32_##T
#define P32_DEFINE_C(T)     typedef struct __attribute__((packed, aligned(4))) { \
    u32 h; \
    const T *tp[0]; \
} P32_c##T
#define P32_DEFINE_S(T)     typedef struct __attribute__((packed, aligned(4))) { \
    u32 h; \
    struct T *tp[0]; \
} P32_struct_##T
#define P32_DEFINE_SC(T)    typedef struct __attribute__((packed, aligned(4))) { \
    u32 h; \
    const struct T *tp[0]; \
} P32_cstruct_##T
#define P32_DEFINE_F(T)     typedef struct __attribute__((packed, aligned(4))) { \
    u32 h; \
    T tp[0]; \
} P32_f##T   /* T is a function pointer type */
#define P32_GET(x)          ((__typeof__(*(x).tp[0]) *)Ptr32_Decode((x).h))
#define P32_SET(x, p)       ((x).h = Ptr32_Encode(p))
#define P32_IS_NULL(x)      ((x).h == 0)
#define P32_POSTINC(x)      ({ __typeof__(P32_GET(x)) p32t_ = P32_GET(x); P32_SET(x, p32t_ + 1); p32t_; })   /* x++ */
#define P32_POSTDEC(x)      ({ __typeof__(P32_GET(x)) p32t_ = P32_GET(x); P32_SET(x, p32t_ - 1); p32t_; })
#define P32_PREINC(x)       ({ P32_SET(x, P32_GET(x) + 1); P32_GET(x); })
#define P32_PREDEC(x)       ({ P32_SET(x, P32_GET(x) - 1); P32_GET(x); })
#define P32_ADD(x, n)       P32_SET(x, P32_GET(x) + (n))   /* x += n */
#define P32_RAW(x)          ((x).h)
#define P32_SET_U32(x, v)   ((x).h = (v))   /* store a raw 32 bit address: a handle value is the address itself (game memory lies below 4 GB) */

u32 Ptr32_Encode(const void *p);
void *Ptr32_Decode(u32 h);
#else
#define P32_DEFINE(T) extern int p32_none_
#define P32_DEFINE_C(T) extern int p32_none_
#define P32_DEFINE_S(T) extern int p32_none_
#define P32_DEFINE_SC(T) extern int p32_none_
#define P32_DEFINE_F(T) extern int p32_none_
#define P32_GET(x)          x              /* x is a postfix expression (a->b, a.b[i]): no parentheses, they would change the code the PS1 compiler generates */
#define P32_SET(x, p)       (x = p)
#define P32_IS_NULL(x)      (x == 0)
#define P32_POSTINC(x)      (x++)
#define P32_POSTDEC(x)      (x--)
#define P32_PREINC(x)       (++x)
#define P32_PREDEC(x)       (--x)
#define P32_ADD(x, n)       (x += n)
#define P32_RAW(x)          ((u32)(uptr)(x))
#define P32_SET_U32(x, v)   (*(u32 *)&x = (v))
#endif
#define P32(T)              P32_##T
#define P32F(T)             P32_f##T   /* handle of a function pointer of type T */
P32_DEFINE(void); P32_DEFINE(char); P32_DEFINE(u8); P32_DEFINE(s8); P32_DEFINE(u16); P32_DEFINE(s16); P32_DEFINE(u32); P32_DEFINE(s32);
P32_DEFINE_C(void); P32_DEFINE_C(char); P32_DEFINE_C(u8); P32_DEFINE_C(s8); P32_DEFINE_C(u16); P32_DEFINE_C(s16); P32_DEFINE_C(u32); P32_DEFINE_C(s32);
#include "p32_types.h"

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
 * is a field of the typed data object of its module (src/data/layout_<module>.c, tools/codegen/gen_layout.py), reached through a linker symbol. */
#define GVAR(type, name, ...)      extern type name __VA_ARGS__
#define GVAR_FAR(type, name, ...)  extern type name __VA_ARGS__ FAR_DATA

#endif
