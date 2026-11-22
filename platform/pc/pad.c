/* PC backend: controller. Port 1 combines the keyboard and an SDL gamepad in a
 * digital pad packet (status, id, active-low buttons). Port 2 is disconnected.
 * No game headers (SDL only). */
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
static SDL_GameController *Controller;

void InitPAD(unsigned char *b1, int l1, unsigned char *b2, int l2)
{
    Buf[0] = b1; Len[0] = l1;
    Buf[1] = b2; Len[1] = l2;
    if (b1 != NULL && l1 > 0) memset(b1, 0xFF, (size_t)l1);
    if (b2 != NULL && l2 > 0) memset(b2, 0xFF, (size_t)l2);
}

int StartPAD(void)
{
    if (!Started && !SDL_WasInit(SDL_INIT_GAMECONTROLLER) &&
        SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "[pad] SDL gamepad initialization failed: %s\n", SDL_GetError());
    }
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
        int i = 0;
        int a;
        int z;
        int n = 0;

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

static unsigned short KeyboardButtons(void)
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
    return b;
}

static unsigned short GamepadButtons(void)
{
    static const struct {
        SDL_GameControllerButton button;
        unsigned short mask;
    } buttons[] = {
        { SDL_CONTROLLER_BUTTON_BACK,          0x0001 },
        { SDL_CONTROLLER_BUTTON_START,         0x0008 },
        { SDL_CONTROLLER_BUTTON_DPAD_UP,       0x0010 },
        { SDL_CONTROLLER_BUTTON_DPAD_RIGHT,    0x0020 },
        { SDL_CONTROLLER_BUTTON_DPAD_DOWN,     0x0040 },
        { SDL_CONTROLLER_BUTTON_DPAD_LEFT,     0x0080 },
        { SDL_CONTROLLER_BUTTON_LEFTSHOULDER,  0x0400 },
        { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, 0x0800 },
        { SDL_CONTROLLER_BUTTON_Y,             0x1000 },
        { SDL_CONTROLLER_BUTTON_B,             0x2000 },
        { SDL_CONTROLLER_BUTTON_A,             0x4000 },
        { SDL_CONTROLLER_BUTTON_X,             0x8000 }
    };
    const int threshold = 16384;
    unsigned short pressed = 0;
    Sint16 x;
    Sint16 y;

    if (!SDL_WasInit(SDL_INIT_GAMECONTROLLER)) {
        return 0xFFFF;
    }
    if (Controller != NULL && !SDL_GameControllerGetAttached(Controller)) {
        SDL_GameControllerClose(Controller);
        Controller = NULL;
    }
    if (Controller == NULL) {
        int count = SDL_NumJoysticks();

        for (int i = 0; i < count && Controller == NULL; i++) {
            if (SDL_IsGameController(i)) {
                Controller = SDL_GameControllerOpen(i);
            }
        }
    }
    if (Controller == NULL) {
        return 0xFFFF;
    }

    for (size_t i = 0; i < sizeof(buttons) / sizeof(buttons[0]); i++) {
        if (SDL_GameControllerGetButton(Controller, buttons[i].button)) {
            pressed |= buttons[i].mask;
        }
    }
    x = SDL_GameControllerGetAxis(Controller, SDL_CONTROLLER_AXIS_LEFTX);
    y = SDL_GameControllerGetAxis(Controller, SDL_CONTROLLER_AXIS_LEFTY);
    if (x <= -threshold) pressed |= 0x0080;
    if (x >= threshold) pressed |= 0x0020;
    if (y <= -threshold) pressed |= 0x0010;
    if (y >= threshold) pressed |= 0x0040;
    if (SDL_GameControllerGetAxis(Controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT) >= threshold) {
        pressed |= 0x0100;
    }
    if (SDL_GameControllerGetAxis(Controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) >= threshold) {
        pressed |= 0x0200;
    }
    return (unsigned short)~pressed;
}

int Plat_FastForwardHeld(void)
{
    SDL_PumpEvents();
    return SDL_GetKeyboardFocus() != NULL && SDL_GetKeyboardState(NULL)[SDL_SCANCODE_TAB];
}

/* Called once per frame (from the vblank). */
void Pad_Update(void)
{
    unsigned short buttons;

    if (!Started || Buf[0] == NULL || Len[0] < 4) {
        return;
    }
    Plat_SetFastForward(Plat_FastForwardHeld());
    buttons = KeyboardButtons() & GamepadButtons() & Scripted();
    Buf[0][0] = 0x00;                       /* status: ok */
    Buf[0][1] = 0x41;                       /* digital pad, 1 halfword of data */
    Buf[0][2] = (unsigned char)(buttons & 0xFF);
    Buf[0][3] = (unsigned char)(buttons >> 8);
    if (Buf[1] != NULL && Len[1] > 0) {
        Buf[1][0] = 0xFF;                   /* no pad in port 2 */
    }
}
