/* PC backend: GPU. A software model of the PS1 GPU: 1024x512 16 bit VRAM, the GP0 packets the game links into its ordering
 * tables (DrawOTag walks them exactly like the hardware DMA does), a small rasteriser, and an SDL2 window that shows the display
 * area of VRAM. No game headers (SDL and the game headers do not mix); the PsyQ structs are read by byte offset:
 *   DISPENV  { RECT disp; RECT screen; u8 isinter, isrgb24, pad0, pad1 }                         (20 bytes)
 *   DRAWENV  { RECT clip; s16 ofs[2]; RECT tw; u16 tpage; u8 dtd, dfe, isbg, r0, g0, b0; ... }  (0x5C bytes with the DR_ENV) */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "plat_host.h"
#include "window_icon.h"

#define VW 1024
#define VH 512

typedef unsigned char u8;

typedef unsigned short u16;

typedef unsigned int u32;

typedef signed short s16;

typedef signed int s32;

typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} Rc;

static u16 Vram[VW * VH];
static unsigned CmdCount[256];
static unsigned LoadCount;
static unsigned LoadPix;   /* statistics for BATMAN_DUMP */

/* drawing state */
static int ClipX0;
static int ClipY0;
static int ClipX1 = VW - 1;
static int ClipY1 = VH - 1;   /* inclusive */
static int OfsX;
static int OfsY;
static u16 DrawTpage;       /* bits 0-3 x/64, 4 y/256, 5-6 abr, 7-8 colour depth */
/* display state */
static Rc DispRect = { 0, 0, 320, 240 };
static int DispOn = 1;
static int DispRgb24;      /* DISPENV.isrgb24: the display area is read as 24 bit pixels (movies) */
static int TexRgb24;

static SDL_Window *Win;
static SDL_Renderer *Ren;
static int RendererVSync;
static SDL_Texture *Tex;
static int TexW;
static int TexH;
static int BufferCombos;
static int RhythmControls;
static void (*DrawCompleteCallback)(void);
static int CallingDrawComplete;

/* GPU commands and VRAM transfers finish synchronously on the host. */
static void NotifyDrawComplete(void)
{
    if (DrawCompleteCallback != NULL && !CallingDrawComplete) {
        CallingDrawComplete = 1;
        DrawCompleteCallback();
        CallingDrawComplete = 0;
    }
}

int Plat_BufferCombosEnabled(void)
{
    return BufferCombos;
}

int Plat_RhythmControlsEnabled(void)
{
    return RhythmControls;
}

/* ---- window ---- */
static void EnsureWindow(void)
{
    SDL_RendererInfo info;

    if (Win != NULL) {
        return;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        fprintf(stderr, "[gpu] SDL_Init failed: %s\n", SDL_GetError());
        exit(1);
    }
    Win = SDL_CreateWindow("Batman & Robin (PC) - Classic combos", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 480, SDL_WINDOW_RESIZABLE);
    Ren = Win != NULL ? SDL_CreateRenderer(Win, -1, SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (Ren == NULL) {
        Ren = Win != NULL ? SDL_CreateRenderer(Win, -1, SDL_RENDERER_SOFTWARE) : NULL;
    }
    if (Ren == NULL) {
        fprintf(stderr, "[gpu] cannot create the window: %s\n", SDL_GetError());
        exit(1);
    }
    if (SDL_GetRendererInfo(Ren, &info) == 0) {
        RendererVSync = (info.flags & SDL_RENDERER_PRESENTVSYNC) != 0;
    }
    Plat_SetWindowIcon(Win);
    SDL_RenderSetLogicalSize(Ren, 640, 480);
}

/* Shows the display area of VRAM (15 bit) in the window and handles the window events. */
volatile unsigned long HostFrames;   /* shown frames (read by the watchdog in host.c) */
static int Refreshing;               /* 1 while Gpu_Refresh re-shows the display: no frame counting, hashes or dumps */
static int PresentedSinceVSync;

void Gpu_Present(void)
{
    static int fastForward;
    static int presentEvery = 1;
    static int framesUntilPresent;
    int fastForwardActive = Plat_FastForwardActive();

    if (!Refreshing) {
        HostFrames++;
        PresentedSinceVSync = 1;
    }
    SDL_Event ev;
    void *pix;
    int pitch;
    int x;
    int y;
    int w = DispRect.w > 0 ? DispRect.w : 320;
    int h = DispRect.h > 0 ? DispRect.h : 240;

    EnsureWindow();
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            exit(0);
        }
        if (ev.type == SDL_KEYDOWN && ev.key.keysym.scancode == SDL_SCANCODE_F6 && !ev.key.repeat) {
            const char *title;

            if (ev.key.keysym.mod & KMOD_SHIFT) {
                BufferCombos = !BufferCombos;
            } else {
                RhythmControls = !RhythmControls;
            }
            if (RhythmControls) {
                title = "Batman & Robin (PC) - Two-button combat";
            } else {
                title = BufferCombos ? "Batman & Robin (PC) - Buffered combos" : "Batman & Robin (PC) - Classic combos";
            }
            SDL_SetWindowTitle(Win, title);
        }
    }
    if (w > VW) w = VW;
    if (h > VH) h = VH;
    if (Tex == NULL || TexW != w || TexH != h || TexRgb24 != DispRgb24) {
        if (Tex != NULL) {
            SDL_DestroyTexture(Tex);
        }
        Tex = SDL_CreateTexture(Ren, DispRgb24 ? SDL_PIXELFORMAT_RGB24 : SDL_PIXELFORMAT_ARGB1555, SDL_TEXTUREACCESS_STREAMING, w, h);
        TexRgb24 = DispRgb24;
        TexW = w;
        TexH = h;
    }
    {   /* BATMAN_FRAMEHASH=file: one line "frame hash" per presented frame (FNV-1a of the display area), to compare two builds */
        static FILE *hf;
        static int hn;
        static int hinit;

        if (!hinit) {
            const char *hp = getenv("BATMAN_FRAMEHASH");

            hinit = 1;
            hf = hp != NULL ? fopen(hp, "w") : NULL;
        }
        if (hf != NULL && !Refreshing) {
            unsigned hv = 2166136261u;

            for (y = 0; y < h; y++) {
                const u16 *src = &Vram[((DispRect.y + y) & (VH - 1)) * VW];

                for (x = 0; x < w; x++) {
                    hv = (hv ^ (DispOn ? (src[(DispRect.x + x) & (VW - 1)] & 0x7FFF) : 0u)) * 16777619u;
                }
            }
            fprintf(hf, "%d %08x\n", ++hn, hv);
            fflush(hf);
        }
    }
    if (DispRgb24 && SDL_LockTexture(Tex, NULL, &pix, &pitch) == 0) {
        for (y = 0; y < h; y++) {   /* 24 bit: 3 bytes per pixel straight from the VRAM line (little endian halfwords) */
            u8 *dst = (u8 *)pix + y * pitch;
            const u16 *src = &Vram[((DispRect.y + y) & (VH - 1)) * VW];

            for (x = 0; x < w * 3; x++) {
                u16 c = src[(DispRect.x + (x >> 1)) & (VW - 1)];

                dst[x] = DispOn ? (u8)((x & 1) ? c >> 8 : c) : 0;
            }
        }
        SDL_UnlockTexture(Tex);
    } else if (!DispRgb24 && SDL_LockTexture(Tex, NULL, &pix, &pitch) == 0) {
        for (y = 0; y < h; y++) {
            u16 *dst = (u16 *)((u8 *)pix + y * pitch);
            const u16 *src = &Vram[((DispRect.y + y) & (VH - 1)) * VW];

            for (x = 0; x < w; x++) {
                u16 c = DispOn ? src[(DispRect.x + x) & (VW - 1)] : 0;

                /* PS1 bit 15 is the mask bit, not alpha; BGR555 -> ARGB1555 */
                dst[x] = (u16)(0x8000 | ((c & 0x1F) << 10) | (c & 0x3E0) | ((c >> 10) & 0x1F));
            }
        }
        SDL_UnlockTexture(Tex);
    }
    if (!Refreshing) {   /* debugging aid: BATMAN_DUMP=N writes the display of presented frame N to build/frame.ppm and BATMAN_QUIT=M exits at frame M */
        static int frame;
        const char *d = getenv("BATMAN_DUMP");
        const char *q = getenv("BATMAN_QUIT");

        frame++;
        {   /* BATMAN_CAMLOG=N: every N presented frames print the current camera block (position, target actor position, mode, override, flags) */
            extern int *CurrentCameraBlock;
            extern int *CameraObjects[];
            extern int *SecondCameraObject;
            const char *cl = getenv("BATMAN_CAMLOG");
            int *c = CurrentCameraBlock;
            int *t;

            if (cl != NULL && c != NULL && frame % atoi(cl) == 0) {
                t = (int *)c[0x34 / 4];
                fprintf(stderr, "[cam] f%d cur=%s pos=%d,%d,%d tgt=%s tpos=%d,%d,%d mode=%X ovr=%X flags=%X goal=%d,%d,%d\n", frame,
                        c == CameraObjects[0] ? "main" : c == SecondCameraObject ? "second" : "?", c[0], c[1], c[2],
                        t == NULL ? "none" : "act", t ? t[0] : 0, t ? t[1] : 0, t ? t[2] : 0, ((unsigned short *)c)[0x86 / 2],
                        ((unsigned short *)c)[0x88 / 2], c[0x60 / 4], c[0x44 / 4], c[0x48 / 4], c[0x4C / 4]);
            }
        }
        if (getenv("BATMAN_TRACE") != NULL && frame % 60 == 0) fprintf(stderr, "[gpu] present %d\n", frame);
        if (d != NULL && frame == atoi(d)) {
            int i;
            int nz = 0;

            for (i = 0; i < 256; i++) if (CmdCount[i]) fprintf(stderr, "[gpu] cmd %02X x%u\n", i, CmdCount[i]);
            for (i = 0; i < VW * VH; i++) nz += Vram[i] != 0;
            fprintf(stderr, "[gpu] LoadImage x%u (%u px), non-zero VRAM %d, disp %d,%d %dx%d\n", LoadCount, LoadPix, nz, DispRect.x, DispRect.y, DispRect.w, DispRect.h);
            FILE *f = fopen("build/frame.ppm", "wb");
            int full = getenv("BATMAN_DUMP_FULL") != NULL;
            int ox = full ? 0 : DispRect.x;
            int oy = full ? 0 : DispRect.y;

            if (full) { w = VW; h = VH; }

            if (f != NULL) {
                fprintf(f, "P6\n%d %d\n255\n", w, h);
                for (y = 0; y < h; y++) {
                    for (x = 0; x < w; x++) {
                        u16 c = Vram[((oy + y) & (VH - 1)) * VW + ((ox + x) & (VW - 1))];

                        if (DispRgb24 && !full) {   /* 24 bit display: 3 bytes per pixel from the line */
                            const u8 *line = (const u8 *)&Vram[((oy + y) & (VH - 1)) * VW + (ox & (VW - 1))];

                            fputc(line[x * 3], f);
                            fputc(line[x * 3 + 1], f);
                            fputc(line[x * 3 + 2], f);
                            continue;
                        }
                        fputc((c & 0x1F) << 3, f);
                        fputc(((c >> 5) & 0x1F) << 3, f);
                        fputc(((c >> 10) & 0x1F) << 3, f);
                    }
                }
                fclose(f);
            }
        }
        if (q != NULL && frame >= atoi(q)) {
            exit(0);
        }
    }
    if (fastForward != fastForwardActive) {
        fastForward = fastForwardActive;
        presentEvery = 1;
        if (RendererVSync && SDL_RenderSetVSync(Ren, !fastForward) != 0 && fastForward) {
            /* Keep the display refresh rate from setting the game speed. */
            presentEvery = FAST_FORWARD_MULTIPLIER;
        }
        framesUntilPresent = 0;
    }
    if (framesUntilPresent != 0) {
        framesUntilPresent--;
        return;
    }
    framesUntilPresent = presentEvery - 1;
    SDL_RenderClear(Ren);
    SDL_RenderCopy(Ren, Tex, NULL, NULL);
    SDL_RenderPresent(Ren);
}

/* The real display shows VRAM continuously, here the window is only updated by PutDispEnv. Gpu_Refresh shows the display area
 * again with the current mask, so changes made after the last PutDispEnv become visible (loading screen: SetDispMask(0),
 * PutDispEnv, progress bar, SetDispMask(1) and then a long load without frames). Called by SetDispMask and, when no frame was
 * presented since the previous call, by VSync. */
void Gpu_Refresh(void)
{
    if (Ren == NULL) {
        return;
    }
    Refreshing = 1;
    Gpu_Present();
    Refreshing = 0;
}

void Gpu_VSyncRefresh(void)
{
    if (PresentedSinceVSync) {
        PresentedSinceVSync = 0;
        return;
    }
    Gpu_Refresh();
}

/* ---- pixels ---- */
static int Clamp255(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

static u16 Pack(int r, int g, int b)
{
    return (u16)((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10));
}

/* Writes one pixel with the given 8 bit colour; semi = blend with the background using the abr mode. */
static void PutPixel(int x, int y, int r, int g, int b, int semi, int abr)
{
    u16 *p;

    if (x < ClipX0 || x > ClipX1 || y < ClipY0 || y > ClipY1 || x < 0 || y < 0 || x >= VW || y >= VH) {
        return;
    }
    p = &Vram[y * VW + x];
    if (semi) {
        int br = (*p & 0x1F) << 3;
        int bg = ((*p >> 5) & 0x1F) << 3;
        int bb = ((*p >> 10) & 0x1F) << 3;

        switch (abr) {
        case 0: r = (br + r) / 2; g = (bg + g) / 2; b = (bb + b) / 2; break;
        case 1: r = br + r; g = bg + g; b = bb + b; break;
        case 2: r = br - r; g = bg - g; b = bb - b; break;
        default: r = br + r / 4; g = bg + g / 4; b = bb + b / 4; break;
        }
        r = Clamp255(r); g = Clamp255(g); b = Clamp255(b);
    }
    *p = Pack(r, g, b);
}

/* Texel fetch: returns the 16 bit value (0 = transparent) of texture coordinate (u, v) for page `tp` and clut `clut`. */
static u16 Texel(u16 tp, u16 clut, int u, int v)
{
    int bx = (tp & 0xF) * 64;
    int by = ((tp >> 4) & 1) * 256;
    int mode = (tp >> 7) & 3;
    int cx = (clut & 0x3F) * 16;
    int cy = (clut >> 6) & 0x1FF;

    u &= 255;
    v &= 255;
    if (mode == 0) {
        u16 w = Vram[((by + v) & (VH - 1)) * VW + ((bx + (u >> 2)) & (VW - 1))];

        return Vram[(cy & (VH - 1)) * VW + ((cx + ((w >> ((u & 3) * 4)) & 0xF)) & (VW - 1))];
    }
    if (mode == 1) {
        u16 w = Vram[((by + v) & (VH - 1)) * VW + ((bx + (u >> 1)) & (VW - 1))];

        return Vram[(cy & (VH - 1)) * VW + ((cx + ((w >> ((u & 1) * 8)) & 0xFF)) & (VW - 1))];
    }
    return Vram[((by + v) & (VH - 1)) * VW + ((bx + u) & (VW - 1))];
}

typedef struct {
    int x;
    int y;
    int r;
    int g;
    int b;
    int u;
    int v;
} Vtx;

typedef struct {
    int textured;
    int raw;
    int semi;
    int gouraud;
    u16 tpage;
    u16 clut;
} Mode;

/* Shades and writes one pixel of a primitive. */
static void Shade(int x, int y, int r, int g, int b, int u, int v, const Mode *m)
{
    if (m->textured) {
        u16 t = Texel(m->tpage, m->clut, u, v);
        int semi = m->semi;
        int tr;
        int tg;
        int tb;

        if (t == 0) {
            return;
        }
        tr = (t & 0x1F) << 3;
        tg = ((t >> 5) & 0x1F) << 3;
        tb = ((t >> 10) & 0x1F) << 3;
        if (!m->raw) {
            tr = Clamp255(tr * r / 128);
            tg = Clamp255(tg * g / 128);
            tb = Clamp255(tb * b / 128);
        }
        if (!(t & 0x8000)) {
            semi = 0;   /* only texels with the semi-transparency bit are blended */
        }
        PutPixel(x, y, tr, tg, tb, semi, (m->tpage >> 5) & 3);
    } else {
        PutPixel(x, y, r, g, b, m->semi, (DrawTpage >> 5) & 3);
    }
}

static int Edge(const Vtx *a, const Vtx *b, int px, int py)
{
    return (b->x - a->x) * (py - a->y) - (b->y - a->y) * (px - a->x);
}

static void Triangle(Vtx a, Vtx b, Vtx c, const Mode *m)
{
    int minx;
    int maxx;
    int miny;
    int maxy;
    int x;
    int y;
    int area;
    Vtx t;

    area = Edge(&a, &b, c.x, c.y);
    if (area == 0) {
        return;
    }
    if (area < 0) {
        t = b; b = c; c = t;
        area = -area;
    }
    minx = a.x < b.x ? a.x : b.x; if (c.x < minx) minx = c.x;
    maxx = a.x > b.x ? a.x : b.x; if (c.x > maxx) maxx = c.x;
    miny = a.y < b.y ? a.y : b.y; if (c.y < miny) miny = c.y;
    maxy = a.y > b.y ? a.y : b.y; if (c.y > maxy) maxy = c.y;
    if (maxx - minx > 1023 || maxy - miny > 511) {
        return;   /* the hardware drops primitives this large */
    }
    if (minx < ClipX0) minx = ClipX0;
    if (maxx > ClipX1) maxx = ClipX1;
    if (miny < ClipY0) miny = ClipY0;
    if (maxy > ClipY1) maxy = ClipY1;
    for (y = miny; y <= maxy; y++) {
        for (x = minx; x <= maxx; x++) {
            int w0 = Edge(&b, &c, x, y);
            int w1 = Edge(&c, &a, x, y);
            int w2 = Edge(&a, &b, x, y);

            if (w0 < 0 || w1 < 0 || w2 < 0) {
                continue;
            }
            /* top-left fill rule: with area > 0 the triangle runs clockwise on screen (y down), so
               the top edges (dy == 0, dx > 0) and left edges (dy < 0) are owned by the triangle;
               pixels exactly on a bottom / right edge are skipped */
            /* BATMAN_EDGE (debug): 0 = old inverted rule, 1 = top-left (default), 2 = all edges drawn */
            {
                static int mode = -1;
                int sgn = 1;

                if (mode < 0) {
                    const char *e = getenv("BATMAN_EDGE");

                    mode = e ? atoi(e) : 1;
                }
                if (mode == 2) {
                    sgn = 0;
                } else if (mode == 0) {
                    sgn = -1;
                }
                if (sgn != 0 &&
                    ((w0 == 0 && ((c.y - b.y) * sgn > 0 || ((c.y - b.y) == 0 && (c.x - b.x) * sgn < 0))) ||
                     (w1 == 0 && ((a.y - c.y) * sgn > 0 || ((a.y - c.y) == 0 && (a.x - c.x) * sgn < 0))) ||
                     (w2 == 0 && ((b.y - a.y) * sgn > 0 || ((b.y - a.y) == 0 && (b.x - a.x) * sgn < 0))))) {
                    continue;
                }
            }
            if (m->gouraud || m->textured) {
                int r = (w0 * a.r + w1 * b.r + w2 * c.r) / area;
                int g = (w0 * a.g + w1 * b.g + w2 * c.g) / area;
                int bl = (w0 * a.b + w1 * b.b + w2 * c.b) / area;
                /* round to the nearest texel (plain division truncates and makes 1:1 sprites sample the neighbour) */
                int u = (2 * (w0 * a.u + w1 * b.u + w2 * c.u) + area) / (2 * area);
                int v = (2 * (w0 * a.v + w1 * b.v + w2 * c.v) + area) / (2 * area);

                Shade(x, y, r, g, bl, u, v, m);
            } else {
                Shade(x, y, a.r, a.g, a.b, 0, 0, m);
            }
        }
    }
}

static void Line(Vtx a, Vtx b, const Mode *m)
{
    int dx = b.x - a.x;
    int dy = b.y - a.y;
    int n = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
    int i;

    if (n > 2048) {
        return;
    }
    for (i = 0; i <= n; i++) {
        int x = n ? a.x + dx * i / n : a.x;
        int y = n ? a.y + dy * i / n : a.y;
        int r = n ? a.r + (b.r - a.r) * i / n : a.r;
        int g = n ? a.g + (b.g - a.g) * i / n : a.g;
        int bl = n ? a.b + (b.b - a.b) * i / n : a.b;

        PutPixel(x, y, r, g, bl, m->semi, (DrawTpage >> 5) & 3);
    }
}

/* ---- GP0 packets ---- */
static s32 Sx(u32 w) { return (s32)(((int)(w & 0x7FF) << 21) >> 21); }
static s32 Sy(u32 w) { return (s32)(((int)((w >> 16) & 0x7FF) << 21) >> 21); }

static void SetVtxPos(Vtx *v, u32 w)
{
    v->x = (s16)(w & 0xFFFF) + OfsX;
    v->y = (s16)(w >> 16) + OfsY;
}

static void SetCol(Vtx *v, u32 w)
{
    v->r = w & 0xFF;
    v->g = (w >> 8) & 0xFF;
    v->b = (w >> 16) & 0xFF;
}

static void FillRect(u32 col, int x, int y, int w, int h)
{
    int ix;
    int iy;
    u16 c = Pack(col & 0xFF, (col >> 8) & 0xFF, (col >> 16) & 0xFF);

    x &= 0x3F0;
    y &= 0x1FF;
    w = ((w & 0x3FF) + 0xF) & ~0xF;
    h &= 0x1FF;
    for (iy = 0; iy < h; iy++) {
        for (ix = 0; ix < w; ix++) {
            Vram[((y + iy) & (VH - 1)) * VW + ((x + ix) & (VW - 1))] = c;
        }
    }
}

/* Executes one GP0 command whose words are w[0..n-1]. */

static void Command(const u32 *w, int n)
{
    u32 cmd = w[0] >> 24;
    Mode m;

    CmdCount[cmd]++;
    if (getenv("BATMAN_TRACE") != NULL && CmdCount[cmd] <= 3) {
        int i;

        fprintf(stderr, "[gpu] cmd %02X:", cmd);
        for (i = 0; i < n && i < 12; i++) fprintf(stderr, " %08X", w[i]);
        fprintf(stderr, "  (clip %d,%d-%d,%d ofs %d,%d)\n", ClipX0, ClipY0, ClipX1, ClipY1, OfsX, OfsY);
    }

    memset(&m, 0, sizeof(m));
    if (cmd >= 0x20 && cmd < 0x40) {
        int quad = (cmd >> 3) & 1;
        int nv = quad ? 4 : 3;
        int i;
        int k = 1;
        Vtx v[4];

        m.gouraud = (cmd >> 4) & 1;
        m.textured = (cmd >> 2) & 1;
        m.semi = (cmd >> 1) & 1;
        m.raw = cmd & 1;
        m.tpage = DrawTpage;
        memset(v, 0, sizeof(v));
        for (i = 0; i < nv; i++) {
            if (i == 0 || m.gouraud) {
                SetCol(&v[i], w[i == 0 ? 0 : k++]);
            } else {
                v[i].r = v[0].r; v[i].g = v[0].g; v[i].b = v[0].b;
            }
            if (k >= n) return;
            SetVtxPos(&v[i], w[k++]);
            if (m.textured) {
                if (k >= n) return;
                v[i].u = w[k] & 0xFF;
                v[i].v = (w[k] >> 8) & 0xFF;
                if (i == 0) m.clut = (u16)(w[k] >> 16);
                if (i == 1) {
                    m.tpage = (u16)(w[k] >> 16);
                    DrawTpage = (u16)((DrawTpage & ~0x1FF) | (m.tpage & 0x1FF));
                }
                k++;
            }
        }
        if (m.semi && !m.textured) {
            /* flat/gouraud semi-transparent polygons use the abr of the current draw mode */
        }
        Triangle(v[0], v[1], v[2], &m);
        if (quad) {
            Triangle(v[1], v[2], v[3], &m);
        }
    } else if (cmd >= 0x40 && cmd < 0x60) {
        int gour = (cmd >> 4) & 1;
        int poly = (cmd >> 3) & 1;
        int k = 1;
        Vtx a;
        Vtx b;

        m.semi = (cmd >> 1) & 1;
        memset(&a, 0, sizeof(a));
        SetCol(&a, w[0]);
        if (n < 3) return;
        SetVtxPos(&a, w[k++]);
        for (;;) {
            if (gour && k < n) {
                SetCol(&b, w[k++]);
            } else {
                b.r = a.r; b.g = a.g; b.b = a.b;
            }
            if (k >= n) break;
            SetVtxPos(&b, w[k++]);
            Line(a, b, &m);
            a = b;
            if (!poly) break;
            if (k < n && (w[k] & 0xF000F000) == 0x50005000) break;
        }
    } else if (cmd >= 0x60 && cmd < 0x80) {
        int size = (cmd >> 3) & 3;
        int tex = (cmd >> 2) & 1;
        int k = 1;
        int rw = 1;
        int rh = 1;
        int x;
        int y;
        int ix;
        int iy;
        int u0 = 0;
        int v0 = 0;
        Vtx p;

        m.textured = tex;
        m.semi = (cmd >> 1) & 1;
        m.raw = cmd & 1;
        m.tpage = DrawTpage;
        memset(&p, 0, sizeof(p));
        SetCol(&p, w[0]);
        SetVtxPos(&p, w[k++]);
        if (tex) {
            u0 = w[k] & 0xFF;
            v0 = (w[k] >> 8) & 0xFF;
            m.clut = (u16)(w[k] >> 16);
            k++;
        }
        if (size == 0) { rw = w[k] & 0x3FF; rh = (w[k] >> 16) & 0x1FF; }
        else if (size == 2) { rw = rh = 8; }
        else if (size == 3) { rw = rh = 16; }
        x = p.x; y = p.y;
        for (iy = 0; iy < rh; iy++) {
            for (ix = 0; ix < rw; ix++) {
                Shade(x + ix, y + iy, p.r, p.g, p.b, u0 + ix, v0 + iy, &m);
            }
        }
    } else if (cmd == 0x02) {
        if (n >= 3) FillRect(w[0], (int)(w[1] & 0xFFFF), (int)(w[1] >> 16), (int)(w[2] & 0xFFFF), (int)(w[2] >> 16));
    } else if (cmd == 0xE1) {
        DrawTpage = (u16)(w[0] & 0x1FF);
    } else if (cmd == 0xE3) {
        ClipX0 = w[0] & 0x3FF; ClipY0 = (w[0] >> 10) & 0x1FF;
    } else if (cmd == 0xE4) {
        ClipX1 = w[0] & 0x3FF; ClipY1 = (w[0] >> 10) & 0x1FF;
    } else if (cmd == 0xE5) {
        OfsX = Sx(w[0]); OfsY = (s32)(((int)((w[0] >> 11) & 0x7FF) << 21) >> 21);
    }
    (void)Sy;
}

/* How many words a command takes when it is read from a stream of words (used for packets that carry several commands). */
static int CmdWords(u32 first)
{
    u32 cmd = first >> 24;

    if (cmd >= 0xE1 && cmd <= 0xE6) return 1;
    if (cmd == 0x02) return 3;
    return 0;
}

static u32 *Resolve(u32 tag)
{
    return Plat_ResolveTag(tag);   /* the arena or an object of the program image */
}

static void Packet(const u32 *p, int len)
{
    u32 first = p[0] >> 24;

    if (len <= 0) {
        return;
    }
    if (first >= 0xE1 && first <= 0xE6) {
        int i;

        for (i = 0; i < len; i++) {
            Command(&p[i], 1);   /* DR_MODE / DR_ENV: one command per word */
        }
        return;
    }
    Command(p, len);
}

// 0x8005BD04
/* Draws one GPU packet and signals completion. */
void DrawPrim(void *prim)
{
    const u32 *t = (const u32 *)prim;

    Packet(t + 1, (int)(t[0] >> 24));
    NotifyDrawComplete();
}

/* Is the memory behind a chain link readable? (VirtualQuery, not IsBadReadPtr: that one raises first-chance exceptions that stop a debugger.) */
typedef struct {
    void *base;
    void *allocBase;
    unsigned long allocProtect;
    unsigned long size;
    unsigned long State;
    unsigned long Protect;
    unsigned long Type;
} MemInfo;   /* MEMORY_BASIC_INFORMATION (windows.h clashes with the names here) */
unsigned long __stdcall VirtualQuery(const void *p, MemInfo *mi, unsigned long len);

static int Readable(const void *p)
{
    MemInfo mi;

    if (VirtualQuery(p, &mi, sizeof(mi)) == 0 || mi.State != 0x1000 /* MEM_COMMIT */) {
        return 0;
    }
    return (mi.Protect & (0x01 /* PAGE_NOACCESS */ | 0x100 /* PAGE_GUARD */)) == 0;
}

// 0x8005BD64
/* Draws the packets in an ordering table and signals completion once. */
void DrawOTag(u32 *ot)
{
    u32 *p = ot;
    u32 *prev = ot;
    int guard = 0;

    while (p != NULL && guard++ < 200000) {
        u32 tag = p[0];

        prev = p;
        if ((tag >> 24) > 0x20) {
            /* no primitive of the game is longer than 32 words: a clobbered tag (the words run as garbage commands otherwise) */
            static int ReportedLen;

            if (ReportedLen++ < 20) {
                fprintf(stderr, "[gpu] bad packet length %u in the tag 0x%08X at %p: list cut\n", (unsigned)(tag >> 24), (unsigned)tag, (void *)p);
            }
            break;
        }
        Packet(p + 1, (int)(tag >> 24));
        if ((tag & 0x00FFFFFF) == 0x00FFFFFF) {
            break;
        }
        p = Resolve(tag);
        if (!Plat_InArena(p) && (!Readable(p) || !Readable((const char *)p + 7))) {
            static int Reported;

            if (Reported++ < 20) {
                fprintf(stderr, "[gpu] bad link 0x%06X in the ordering table chain (previous packet %p, tag 0x%08X): list cut\n", (unsigned)(tag & 0xFFFFFF), (void *)prev, (unsigned)tag);
                fprintf(stderr, "[gpu]   words from prev-16: %08X %08X %08X %08X | %08X %08X %08X %08X %08X %08X %08X %08X\n",
                        prev[-4], prev[-3], prev[-2], prev[-1], prev[0], prev[1], prev[2], prev[3], prev[4], prev[5], prev[6], prev[7]);
            }
            break;
        }
    }
    NotifyDrawComplete();
}

void ClearOTagR(u32 *ot, int length)
{
    int i;

    for (i = length - 1; i > 0; i--) {
        ot[i] = (u32)(size_t)&ot[i - 1] & 0x00FFFFFF;
    }
    ot[0] = 0x00FFFFFF;
}

void AddPrim(void *ot, void *prim)
{
    u32 *o = (u32 *)ot;
    u32 *p = (u32 *)prim;

    p[0] = (p[0] & 0xFF000000) | (o[0] & 0x00FFFFFF);
    o[0] = (o[0] & 0xFF000000) | ((u32)(size_t)p & 0x00FFFFFF);
}

/* ---- VRAM transfers ---- */
// 0x8005BA28
/* Copies host pixels into a VRAM rectangle and signals completion. */
void LoadImage(Rc *r, void *data)
{
    LoadCount++;
    LoadPix += (unsigned)(r->w * r->h);
    const u16 *s = (const u16 *)data;
    int x;
    int y;

    for (y = 0; y < r->h; y++) {
        for (x = 0; x < r->w; x++) {
            Vram[((r->y + y) & (VH - 1)) * VW + ((r->x + x) & (VW - 1))] = *s++;
        }
    }
    NotifyDrawComplete();
}

// 0x8005BA8C
/* Copies a VRAM rectangle into host memory and signals completion. */
int StoreImage(Rc *r, void *data)
{
    u16 *d = (u16 *)data;
    int x;
    int y;

    for (y = 0; y < r->h; y++) {
        for (x = 0; x < r->w; x++) {
            *d++ = Vram[((r->y + y) & (VH - 1)) * VW + ((r->x + x) & (VW - 1))];
        }
    }
    NotifyDrawComplete();
    return 0;
}

// 0x8005B8F8
/* Fills a VRAM rectangle with a solid color and signals completion. */
int ClearImage(Rc *r, u8 cr, u8 cg, u8 cb)
{
    int x;
    int y;
    u16 c = Pack(cr, cg, cb);

    for (y = 0; y < r->h; y++) {
        for (x = 0; x < r->w; x++) {
            Vram[((r->y + y) & (VH - 1)) * VW + ((r->x + x) & (VW - 1))] = c;
        }
    }
    NotifyDrawComplete();
    return 0;
}

int LoadClut(const u16 *clut, int x, int y)
{
    Rc r;

    r.x = (s16)x; r.y = (s16)y; r.w = 256; r.h = 1;
    LoadImage(&r, (void *)clut);
    return (y << 6) | ((x >> 4) & 0x3F);
}

u16 GetClut(int x, int y)
{
    return (u16)((y << 6) | ((x >> 4) & 0x3F));
}

int GetTPage(int tp, int abr, int x, int y)
{
    return ((tp & 3) << 7) | ((abr & 3) << 5) | ((y & 0x100) >> 4) | ((x & 0x3FF) >> 6);
}

/* ---- environments ---- */
void SetDefDispEnv(void *env, int x, int y, int w, int h)
{
    s16 *e = (s16 *)env;

    memset(env, 0, 20);
    e[0] = (s16)x; e[1] = (s16)y; e[2] = (s16)w; e[3] = (s16)h;
    e[4] = 0; e[5] = 0; e[6] = (s16)w; e[7] = (s16)h;   /* screen RECT (bytes 8..15): 0,0 and the same size; the game sets the real values. Bytes 16..19 (isinter, isrgb24) stay 0 */
}

void SetDefDrawEnv(void *env, int x, int y, int w, int h)
{
    s16 *e = (s16 *)env;
    u8 *b = (u8 *)env;

    memset(env, 0, 0x5C);
    e[0] = (s16)x; e[1] = (s16)y; e[2] = (s16)w; e[3] = (s16)h;
    e[4] = (s16)x; e[5] = (s16)y;       /* ofs */
    b[0x16 + 0] = 1;                    /* dtd */
}

void PutDispEnv(void *env)
{
    const s16 *e = (const s16 *)env;

    DispRect.x = e[0]; DispRect.y = e[1]; DispRect.w = e[2]; DispRect.h = e[3];
    DispRgb24 = ((const u8 *)env)[0x11] != 0;
    Gpu_Present();
}

void PutDrawEnv(void *env)
{
    const s16 *e = (const s16 *)env;
    const u8 *b = (const u8 *)env;

    ClipX0 = e[0]; ClipY0 = e[1];
    ClipX1 = e[0] + e[2] - 1; ClipY1 = e[1] + e[3] - 1;
    OfsX = e[4]; OfsY = e[5];
    DrawTpage = *(const u16 *)(b + 0x14);
    if (b[0x18]) {   /* isbg: clear the drawing area with (r0, g0, b0) */
        Rc r;

        r.x = e[0]; r.y = e[1]; r.w = e[2]; r.h = e[3];
        ClearImage(&r, b[0x19], b[0x1A], b[0x1B]);
    }
}

int ResetGraph(int mode)
{
    (void)mode;
    EnsureWindow();
    ClipX0 = ClipY0 = 0; ClipX1 = VW - 1; ClipY1 = VH - 1;
    OfsX = OfsY = 0;
    return 0;
}

void SetDispMask(int mask)
{
    int on = mask != 0;

    if (on != DispOn) {
        DispOn = on;
        Gpu_Refresh();   /* the real display follows the mask at once, not at the next PutDispEnv */
    }
}

int DrawSync(int mode)
{
    (void)mode;
    return 0;
}

// 0x8005B66C
/* Registers a GPU completion callback and returns the previous registration. */
void *DrawSyncCallback(void (*cb)(void))
{
    void (*old)(void) = DrawCompleteCallback;

    DrawCompleteCallback = cb;
    return (void *)old;
}

void SetGraphDebug(int level)
{
    (void)level;
}

/* ---- primitive setup helpers (PsyQ setXxx macros as functions) ---- */
static void SetLenCode(void *prim, int len, int code)
{
    u8 *b = (u8 *)prim;

    b[3] = (u8)len;
    b[7] = (u8)code;
}

void SetPolyFT4(void *prim)
{
    SetLenCode(prim, 9, 0x2C);
}

void SetPolyG4(void *prim)
{
    SetLenCode(prim, 8, 0x38);
}

void SetTile(void *prim)
{
    SetLenCode(prim, 3, 0x60);
}


void SetLineG3(void *prim)
{
    u32 *p = (u32 *)prim;

    SetLenCode(prim, 7, 0x58);
    p[7] = 0x55555555;   /* polyline terminator */
}

void SetSemiTrans(void *prim, int on)
{
    u8 *b = (u8 *)prim;

    if (on) b[7] |= 2; else b[7] &= (u8)~2;
}

void SetDrawMode(void *prim, int dfe, int dtd, int tpage, void *tw)
{
    u32 *p = (u32 *)prim;

    ((u8 *)prim)[3] = 2;
    p[1] = 0xE1000000u | (dtd ? 0x200u : 0) | (dfe ? 0x400u : 0) | ((u32)tpage & 0x1FF);
    if (tw != NULL) {
        const s16 *r = (const s16 *)tw;   /* RECT in texture window units of 8 pixels */
        p[2] = 0xE2000000u | (((u32)(-r[2]) & 0xFF) >> 3) | ((((u32)r[0] & 0xFF) >> 3) << 10) | ((((u32)(-r[3]) & 0xFF) >> 3) << 5) | ((((u32)r[1] & 0xFF) >> 3) << 15);
    } else {
        p[2] = 0;
    }
}

void SetDrawTPage(void *prim, int dfe, int dtd, int tpage)
{
    u32 *p = (u32 *)prim;

    ((u8 *)prim)[3] = 1;
    p[1] = 0xE1000000u | (dtd ? 0x200u : 0) | (dfe ? 0x400u : 0) | ((u32)tpage & 0x1FF);
}

void SetTexWindow(void *prim, Rc *r)
{
    u32 *p = (u32 *)prim;

    ((u8 *)prim)[3] = 2;
    p[1] = 0xE2000000u | (((u32)(-r->w) & 0xFF) >> 3) | ((((u32)r->x & 0xFF) >> 3) << 10) | ((((u32)(-r->h) & 0xFF) >> 3) << 5) | ((((u32)r->y & 0xFF) >> 3) << 15);
}

void SetDrawArea(void *prim, Rc *r)
{
    u32 *p = (u32 *)prim;

    ((u8 *)prim)[3] = 2;
    p[1] = 0xE3000000u | ((u32)r->x & 0x3FF) | (((u32)r->y & 0x1FF) << 10);
    p[2] = 0xE4000000u | ((u32)(r->x + r->w - 1) & 0x3FF) | (((u32)(r->y + r->h - 1) & 0x1FF) << 10);
}
