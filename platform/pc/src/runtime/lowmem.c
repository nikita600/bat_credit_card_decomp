/* PC backend: the PS1's low memory. On the PS1 the first 64 KB of RAM (mirrored at 0x80000000 / 0xA0000000) can be read and written
 * like any other memory, and the game does it by accident (a NULL object pointer plus a small offset: the read gives whatever is in the
 * BIOS area, usually 0, the write is harmless). Windows cannot map the pages below 0x10000, so such an access is a crash. Instead of
 * guarding every place in the code, this file makes it work like the console:
 *
 *  - a zero-filled mirror provides the game's "low RAM";
 *  - a vectored exception handler catches an access violation at an address below 0x10000, decodes the faulting x86 instruction just
 *    enough to find the base register of its memory operand, adds the mirror base and single-steps the instruction, then restores
 *    the register if the instruction did not overwrite it. An absolute address (no register) is patched in the code.
 *
 * Not handled (they stay a crash, with the crash window): string instructions (rep movs / stos) and anything that is not in the
 * program's own code. The first accesses are logged ("[lowmem] ...") so the places can still be found: addr2line -e build/pc/batman.exe. */
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include <windows.h>
#include "types.h"

#ifdef _WIN64
#define LOW_MIRROR 0x20000000u   /* x64 absolute disp32 operands sign-extend the displacement */
#define INSTR_PTR(c) ((c)->Rip)
#define REG(r) ((c)->R##r)
#else
#define LOW_MIRROR 0x80000000u
#define INSTR_PTR(c) ((c)->Eip)
#define REG(r) ((c)->E##r)
#endif
#define LOW_SIZE   0x10000u

#ifdef _WIN64
typedef DWORD64 ContextReg;
#else
typedef DWORD ContextReg;
#endif

static __thread int PendingReg = -1;
static __thread ContextReg PendingBumped;
static __thread ContextReg PendingDelta;
static uptr CodeStart;
static uptr CodeEnd;
static uptr Seen[64];
static int SeenCount;

static ContextReg *RegPtr(CONTEXT *c, int r)
{
    switch (r) {
    case 0: return &REG(ax);
    case 1: return &REG(cx);
    case 2: return &REG(dx);
    case 3: return &REG(bx);
    case 4: return &REG(sp);
    case 5: return &REG(bp);
    case 6: return &REG(si);
    case 7: return &REG(di);
#ifdef _WIN64
    case 8: return &c->R8;
    case 9: return &c->R9;
    case 10: return &c->R10;
    case 11: return &c->R11;
    case 12: return &c->R12;
    case 13: return &c->R13;
    case 14: return &c->R14;
    case 15: return &c->R15;
#endif
    default: return NULL;
    }
}

/* Finds the ModRM byte of the instruction at ip: returns its offset, -1 when the instruction has no memory operand through ModRM,
 * -2 for moffs (A0..A3): *abs gets the address offset. Return the effective REX and address-size prefixes. */
static int FindModrm(const unsigned char *ip, int *abs, unsigned *rex, int *addressOverride)
{
    int i = 0;
    unsigned char op;

    for (;; i++) {
        unsigned char b = ip[i];

        if (b == 0x67) {
            *addressOverride = 1;
            continue;
        }
#ifdef _WIN64
        if (b >= 0x40 && b <= 0x4F) {
            *rex = b;
            continue;
        }
        if (b == 0x62 || b == 0xC4 || b == 0xC5) {   /* EVEX and VEX require a different decoder */
            return -1;
        }
#endif
        if (b == 0x66 || b == 0xF0 || b == 0xF2 || b == 0xF3 || b == 0x2E || b == 0x36 || b == 0x3E || b == 0x26 || b == 0x64 || b == 0x65) {
            continue;
        }
        break;
    }
    op = ip[i++];
    if (op >= 0xA0 && op <= 0xA3) {
        *abs = i;
        return -2;
    }
    if (op == 0x0F) {
        unsigned char o2 = ip[i++];

        if (o2 == 0x38 || o2 == 0x3A) {
            i++;
            return i;
        }
        if ((o2 >= 0x80 && o2 <= 0x8F) || o2 == 0x05 || o2 == 0x0B || o2 == 0x31 || o2 == 0xA2 || (o2 >= 0xC8 && o2 <= 0xCF) || o2 == 0x77 || o2 == 0x06 || o2 == 0x07) {
            return -1;
        }
        return i;
    }
    if ((op < 0x40 && (op & 7) < 4) || op == 0x62 || op == 0x63 || op == 0x69 || op == 0x6B || (op >= 0x80 && op <= 0x8F && op != 0x8D) || op == 0xC0 || op == 0xC1 ||
        op == 0xC4 || op == 0xC5 || op == 0xC6 || op == 0xC7 || (op >= 0xD0 && op <= 0xD3) || (op >= 0xD8 && op <= 0xDF) || op == 0xF6 || op == 0xF7 || op == 0xFE || op == 0xFF) {
        return i;
    }
    return -1;
}

static int PatchAddress(unsigned char *p, size_t bytes)
{
    DWORD old;
    uint64_t v = 0;

    if (!VirtualProtect(p, bytes, PAGE_EXECUTE_READWRITE, &old)) {
        return 0;
    }
    memcpy(&v, p, bytes);
    v += LOW_MIRROR;
    memcpy(p, &v, bytes);
    VirtualProtect(p, bytes, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, bytes);
    return 1;
}

static LONG CALLBACK LowMemHandler(EXCEPTION_POINTERS *ep)
{
    EXCEPTION_RECORD *er = ep->ExceptionRecord;
    CONTEXT *c = ep->ContextRecord;
    uptr pc = (uptr)INSTR_PTR(c);

    if (er->ExceptionCode == EXCEPTION_SINGLE_STEP && PendingReg >= 0) {
        ContextReg *r = RegPtr(c, PendingReg);

        if (*r == PendingBumped) {
            *r -= PendingDelta;   /* untouched by the instruction: give the pointer back (a load into the base register keeps its result) */
        }
        PendingReg = -1;
        c->EFlags &= ~0x100u;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2 && er->ExceptionInformation[0] <= 1 && er->ExceptionInformation[1] < LOW_SIZE && PendingReg < 0 &&
        pc >= CodeStart && pc < CodeEnd) {
        unsigned char *ip = (unsigned char *)pc;
        unsigned a = (unsigned)er->ExceptionInformation[1];
        unsigned rex = 0;
        int addressOverride = 0;
        int abs = 0;
        int m;
        int i;
        int mod;
        int rm;
        int base = -1;
        int index = -1;
        int ss = 0;
        int dispOff = -1;
        int known = 0;

        if (IsBadReadPtr(ip, 16)) {
            return EXCEPTION_CONTINUE_SEARCH;
        }
        m = FindModrm(ip, &abs, &rex, &addressOverride);
#ifndef _WIN64
        if (addressOverride) {   /* 16-bit addresses use a different register encoding */
            return EXCEPTION_CONTINUE_SEARCH;
        }
#endif
        if (m == -2) {
            known = PatchAddress(ip + abs, addressOverride ? 4 : sizeof(uptr));
        } else if (m >= 0) {
            unsigned char mr = ip[m];

            mod = mr >> 6;
            rm = mr & 7;
            if (mod != 3) {
                if (rm == 4) {
                    unsigned char sib = ip[m + 1];

                    ss = sib >> 6;
                    index = ((sib >> 3) & 7) | ((rex & 2) << 2);
                    if (index == 4) {
                        index = -1;
                    }
                    base = sib & 7;
                    if (base == 5 && mod == 0) {
                        base = -1;
                        dispOff = m + 2;
                    } else {
                        base |= (rex & 1) << 3;
                    }
                } else if (rm == 5 && mod == 0) {
                    dispOff = m + 1;
                } else {
                    base = rm | ((rex & 1) << 3);
                }
                if (base >= 0) {
                    ContextReg *r = RegPtr(c, base);

                    PendingReg = base;
                    PendingDelta = LOW_MIRROR;
                    *r += LOW_MIRROR;
                    PendingBumped = *r;
                    c->EFlags |= 0x100u;
                    known = 1;
                } else if (index >= 0) {
                    ContextReg *r = RegPtr(c, index);

                    PendingReg = index;
                    PendingDelta = LOW_MIRROR >> ss;
                    *r += PendingDelta;
                    PendingBumped = *r;
                    c->EFlags |= 0x100u;
                    known = 1;
                } else if (dispOff >= 0) {
                    known = PatchAddress(ip + dispOff, 4);
                }
            }
        }
        if (!known) {
            return EXCEPTION_CONTINUE_SEARCH;
        }
        for (i = 0; i < SeenCount; i++) {
            if (Seen[i] == pc) {
                break;
            }
        }
        if (i == SeenCount && SeenCount < 64) {
            Seen[SeenCount++] = pc;
            fprintf(stderr, "[lowmem] %s of 0x%X at 0x%" PRIXPTR " (served from the 0x%X mirror)\n",
                    er->ExceptionInformation[0] ? "write" : "read", a, pc, LOW_MIRROR);
        }
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

void Lowmem_Init(void)
{
    uptr base = (uptr)GetModuleHandleA(NULL);
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    const IMAGE_NT_HEADERS *pe = (const IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    void *p = VirtualAlloc((void *)(uptr)LOW_MIRROR, LOW_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

    if (p == NULL) {
        fprintf(stderr, "[lowmem] cannot map 0x%X (error %lu): accesses below 0x10000 stay crashes\n", LOW_MIRROR, GetLastError());
        return;
    }
    CodeStart = base + pe->OptionalHeader.BaseOfCode;
    CodeEnd = CodeStart + pe->OptionalHeader.SizeOfCode;
    AddVectoredExceptionHandler(1, LowMemHandler);
}
