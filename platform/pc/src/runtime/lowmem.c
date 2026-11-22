/* PC backend: the PS1's low memory. On the PS1 the first 64 KB of RAM (mirrored at 0x80000000 / 0xA0000000) can be read and written
 * like any other memory, and the game does it by accident (a NULL object pointer plus a small offset: the read gives whatever is in the
 * BIOS area, usually 0, the write is harmless). Windows cannot map the pages below 0x10000, so such an access is a crash. Instead of
 * guarding every place in the code, this file makes it work like the console:
 *
 *  - the PS1 mirror 0x80000000..0x8000FFFF is mapped (zero filled), the same memory the game sees as "low RAM";
 *  - a vectored exception handler catches an access violation at an address below 0x10000, decodes the faulting x86 instruction just
 *    enough to find the base register of its memory operand, adds 0x80000000 to that register and single-steps the instruction (it now
 *    reads / writes the mirror), then takes the 0x80000000 away again. An absolute address (no register) is patched in the code.
 *
 * Not handled (they stay a crash, with the crash window): string instructions (rep movs / stos) and anything that is not in the
 * program's own code. The first accesses are logged ("[lowmem] ...") so the places can still be found: addr2line -e build/pc/batman.exe. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <windows.h>

#define LOW_MIRROR 0x80000000u
#define LOW_SIZE   0x10000u

static int PendingReg = -1;
static DWORD PendingBumped;
static DWORD PendingDelta;
static unsigned Seen[64];
static int SeenCount;
static unsigned long Total;

static DWORD *RegPtr(CONTEXT *c, int r)
{
    switch (r) {
    case 0: return &c->Eax;
    case 1: return &c->Ecx;
    case 2: return &c->Edx;
    case 3: return &c->Ebx;
    case 4: return &c->Esp;
    case 5: return &c->Ebp;
    case 6: return &c->Esi;
    default: return &c->Edi;
    }
}

/* Finds the ModRM byte of the instruction at ip: returns its offset, -1 when the instruction has no memory operand through ModRM,
 * -2 when it is a moffs form (A0..A3: a 32 bit absolute address follows the opcode, *abs gets its offset). */
static int FindModrm(const unsigned char *ip, int *abs)
{
    int i = 0;
    unsigned char op;

    for (;; i++) {
        unsigned char b = ip[i];

        if (b == 0x66 || b == 0x67 || b == 0xF0 || b == 0xF2 || b == 0xF3 || b == 0x2E || b == 0x36 || b == 0x3E || b == 0x26 || b == 0x64 || b == 0x65) {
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

static void PatchDisp(unsigned char *p)
{
    DWORD old;
    unsigned v;

    memcpy(&v, p, 4);
    v += LOW_MIRROR;
    VirtualProtect(p, 4, PAGE_EXECUTE_READWRITE, &old);
    memcpy(p, &v, 4);
    VirtualProtect(p, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 4);
}

static LONG CALLBACK LowMemHandler(EXCEPTION_POINTERS *ep)
{
    EXCEPTION_RECORD *er = ep->ExceptionRecord;
    CONTEXT *c = ep->ContextRecord;

    if (er->ExceptionCode == EXCEPTION_SINGLE_STEP && PendingReg >= 0) {
        DWORD *r = RegPtr(c, PendingReg);

        if (*r == PendingBumped) {
            *r -= PendingDelta;   /* untouched by the instruction: give the pointer back (a load into the base register keeps its result) */
        }
        PendingReg = -1;
        c->EFlags &= ~0x100u;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2 && er->ExceptionInformation[0] <= 1 && er->ExceptionInformation[1] < LOW_SIZE && PendingReg < 0 &&
        c->Eip >= 0x401000 && c->Eip < 0x1000000) {   /* data accesses of the program's own code only (not an execute fault, not system DLLs) */
        unsigned char *ip = (unsigned char *)(size_t)c->Eip;
        unsigned a = (unsigned)er->ExceptionInformation[1];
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
        m = FindModrm(ip, &abs);
        if (m == -2) {
            PatchDisp(ip + abs);
            known = 1;
        } else if (m >= 0) {
            unsigned char mr = ip[m];

            mod = mr >> 6;
            rm = mr & 7;
            if (mod != 3) {
                if (rm == 4) {
                    unsigned char sib = ip[m + 1];

                    ss = sib >> 6;
                    index = ((sib >> 3) & 7) == 4 ? -1 : (sib >> 3) & 7;
                    base = sib & 7;
                    if (base == 5 && mod == 0) {
                        base = -1;
                        dispOff = m + 2;
                    }
                } else if (rm == 5 && mod == 0) {
                    dispOff = m + 1;
                } else {
                    base = rm;
                }
                if (base >= 0) {
                    DWORD *r = RegPtr(c, base);

                    PendingReg = base;
                    PendingDelta = LOW_MIRROR;
                    *r += LOW_MIRROR;
                    PendingBumped = *r;
                    c->EFlags |= 0x100u;
                    known = 1;
                } else if (index >= 0) {
                    DWORD *r = RegPtr(c, index);

                    PendingReg = index;
                    PendingDelta = LOW_MIRROR >> ss;
                    *r += PendingDelta;
                    PendingBumped = *r;
                    c->EFlags |= 0x100u;
                    known = 1;
                } else if (dispOff >= 0) {
                    PatchDisp(ip + dispOff);
                    known = 1;
                }
            }
        }
        if (!known) {
            return EXCEPTION_CONTINUE_SEARCH;
        }
        Total++;
        for (i = 0; i < SeenCount; i++) {
            if (Seen[i] == c->Eip) {
                break;
            }
        }
        if (i == SeenCount && SeenCount < 64) {
            Seen[SeenCount++] = c->Eip;
            fprintf(stderr, "[lowmem] %s of 0x%X at 0x%08lX (served from the 0x80000000 mirror)\n",
                    er->ExceptionInformation[0] ? "write" : "read", a, (unsigned long)c->Eip);
        }
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

void Lowmem_Init(void)
{
    void *p = VirtualAlloc((void *)LOW_MIRROR, LOW_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

    if (p != (void *)LOW_MIRROR) {
        fprintf(stderr, "[lowmem] cannot map 0x80000000 (error %lu): accesses below 0x10000 stay crashes\n", GetLastError());
        return;
    }
    AddVectoredExceptionHandler(1, LowMemHandler);
}
