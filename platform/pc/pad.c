/* PC backend: controller. InitPAD hands over two raw pad buffers (PsyQ format: status, id, 16 buttons active low, sticks); the
 * host rewrites them every frame from the keyboard (port 1) and reports no controller for port 2.
 *   arrows = d-pad, Z = cross, X = circle, A = square, S = triangle, Q / W = L1 / R1, E / R = L2 / R2, Enter = start,
 *   right shift = select. No game headers (SDL only). */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <string.h>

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

static unsigned short Buttons(void)
{
    const Uint8 *k;
    unsigned short b = 0xFFFF;

    if (!SDL_WasInit(SDL_INIT_VIDEO)) {
        return b;
    }
    k = SDL_GetKeyboardState(NULL);
#define KEY(sc, bit) if (k[sc]) b &= (unsigned short)~(bit)
    KEY(SDL_SCANCODE_RSHIFT, 0x0001);
    KEY(SDL_SCANCODE_RETURN, 0x0008);
    KEY(SDL_SCANCODE_UP, 0x0010);
    KEY(SDL_SCANCODE_RIGHT, 0x0020);
    KEY(SDL_SCANCODE_DOWN, 0x0040);
    KEY(SDL_SCANCODE_LEFT, 0x0080);
    KEY(SDL_SCANCODE_E, 0x0100);
    KEY(SDL_SCANCODE_R, 0x0200);
    KEY(SDL_SCANCODE_Q, 0x0400);
    KEY(SDL_SCANCODE_W, 0x0800);
    KEY(SDL_SCANCODE_S, 0x1000);
    KEY(SDL_SCANCODE_X, 0x2000);
    KEY(SDL_SCANCODE_Z, 0x4000);
    KEY(SDL_SCANCODE_A, 0x8000);
#undef KEY
    return b;
}

/* Called once per frame (from the vblank). */
void Pad_Update(void)
{
    if (!Started || Buf[0] == 0) {
        return;
    }
    SDL_PumpEvents();
    Buf[0][0] = 0x00;                       /* status: ok */
    Buf[0][1] = 0x41;                       /* digital pad, 1 halfword of data */
    Buf[0][2] = (unsigned char)(Buttons() & 0xFF);
    Buf[0][3] = (unsigned char)(Buttons() >> 8);
    if (Buf[1] != 0) {
        Buf[1][0] = 0xFF;                   /* no pad in port 2 */
    }
}
