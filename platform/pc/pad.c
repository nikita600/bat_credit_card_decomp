/* PC backend: controller. InitPAD hands over two raw pad buffers (PsyQ format: status, id, 16 buttons active low, sticks); the
 * host rewrites them every frame from the keyboard (port 1) and reports no controller for port 2.
 *   arrows = d-pad, Z = cross, X = circle, A = square, S = triangle, Q / W = L1 / R1, E / R = L2 / R2, Enter = start,
 *   right shift = select. No game headers (SDL only). */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "plat_host.h"

static unsigned char *Buf[2];
static int Len[2];
static int Started;

void InitPAD(unsigned char *b1, int l1, unsigned char *b2, int l2)
{
    Buf[0] = b1; Len[0] = l1;
    Buf[1] = b2; Len[1] = l2;
    if (b1 != 0) memset(b1, 0xFF, (size_t)l1);
    if (b2 != 0) memset(b2, 0xFF, (size_t)l2);
}

int StartPAD(void)
{
    Started = 1;
    return 1;
}

/* Debug aid: BATMAN_PRESS="start@600-610,cross@900-905" presses buttons for a range of pad updates (frames). Names: select start up
 * right down left l2 r2 l1 r1 triangle circle cross square. */
static unsigned short Scripted(void)
{
    static int frame;
    static const char *names[] = { "select", 0, 0, "start", "up", "right", "down", "left", "l2", "r2", "l1", "r1", "triangle", "circle", "cross", "square" };
    const char *e = getenv("BATMAN_PRESS");
    unsigned short b = 0xFFFF;

    frame++;
    while (e != NULL && *e != 0) {
        char name[16];
        int i = 0, a, z, n = 0;

        while (isalnum((unsigned char)*e) && i < 15) name[i++] = (char)tolower((unsigned char)*e++);
        name[i] = 0;
        if (*e != '@' || sscanf(e, "@%d-%d%n", &a, &z, &n) < 2) break;
        e += n;
        if (*e == ',') e++;
        for (i = 0; i < 16; i++) {
            if (names[i] != 0 && strcmp(names[i], name) == 0 && frame >= a && frame <= z) b &= (unsigned short)~(1u << i);
        }
    }
    return b;
}

static unsigned short Buttons(void)
{
    const Uint8 *k;
    unsigned short b = 0xFFFF;

    if (!SDL_WasInit(SDL_INIT_VIDEO)) {
        return b;
    }
    k = SDL_GetKeyboardState(NULL);
#define KEY(sc, bit) if (k[sc]) b &= (unsigned short)~(bit)
    KEY(SDL_SCANCODE_Q, 0x0001);          /* select */
    KEY(SDL_SCANCODE_E, 0x0008);          /* start */
    KEY(SDL_SCANCODE_W, 0x0010);          /* d-pad up */
    KEY(SDL_SCANCODE_D, 0x0020);          /* right */
    KEY(SDL_SCANCODE_S, 0x0040);          /* down */
    KEY(SDL_SCANCODE_A, 0x0080);          /* left */
    KEY(SDL_SCANCODE_KP_7, 0x0100);       /* L2 */
    KEY(SDL_SCANCODE_KP_9, 0x0200);       /* R2 */
    KEY(SDL_SCANCODE_KP_4, 0x0400);       /* L1 */
    KEY(SDL_SCANCODE_KP_6, 0x0800);       /* R1 */
    KEY(SDL_SCANCODE_KP_5, 0x1000);       /* triangle */
    KEY(SDL_SCANCODE_KP_3, 0x2000);       /* circle */
    KEY(SDL_SCANCODE_KP_2, 0x4000);       /* cross */
    KEY(SDL_SCANCODE_KP_1, 0x8000);       /* square */
#undef KEY
    return (unsigned short)(b & Scripted());
}

int Plat_FastForwardHeld(void)
{
    SDL_PumpEvents();
    return SDL_GetKeyboardFocus() != NULL && SDL_GetKeyboardState(NULL)[SDL_SCANCODE_TAB];
}

/* Called once per frame (from the vblank). */
void Pad_Update(void)
{
    if (!Started || Buf[0] == 0) {
        return;
    }
    Plat_SetFastForward(Plat_FastForwardHeld());
    Buf[0][0] = 0x00;                       /* status: ok */
    Buf[0][1] = 0x41;                       /* digital pad, 1 halfword of data */
    {
        unsigned short bt = Buttons();

        Buf[0][2] = (unsigned char)(bt & 0xFF);
        Buf[0][3] = (unsigned char)(bt >> 8);
    }
    if (Buf[1] != 0) {
        Buf[1][0] = 0xFF;                   /* no pad in port 2 */
    }
}
