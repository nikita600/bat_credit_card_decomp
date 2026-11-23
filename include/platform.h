/* platform.h: the interface between the game logic and the machine.
 *
 * Prototypes of every SDK (PsyQ) and libc function the game code calls, by subsystem. Names are still the
 * PsyQ names. Included at the end of game.h (it needs the types defined there: Rect, Vec3, Matrix,
 * Ovl1SVec, Spu*Attr). Edit by hand: it was generated once by tools/platform_inventory.py, which now only
 * reports (docs/reports/platform_inventory.md) and no longer writes this file. A new SDK call gets its prototype
 * here, nowhere else.
 */
#ifndef PLATFORM_H
#define PLATFORM_H
#include "types.h"
#include "platform_hw.h"

/* ---- Card ---- */
void InitCARD(int val);
void StartCARD(void);

/* ---- Cd ---- */
int CdControl(u8 com, const u8 *param, u8 *result);
int CdControlB(u8 com, const u8 *param, u8 *result);
int CdFlush(void);
int CdInit(void);
u8 * CdIntToPos(int i, u8 *loc);
int CdMode(void);
int CdPlay(int mode, const int *tracks, int offset);
int CdPosToInt(const u8 *loc);
int CdRead(int sectors, void *dest, int mode);
int CdRead2(int mode);
int CdReadSync(int mode, u8 *result);
void * CdReadyCallback(void (*cb)(int));
int CdSearchFile(void *file, const char *name);
void CdSetDebug(int level);
int CdSync(int mode, u8 *result);
void StCdInterrupt(void);
void StFreeRing(u32 *addr);
int StGetNext(u32 **addr, u32 **header);
void StSetStream(int is24, u32 start, u32 end, void *f1, void *f2);
void StUnSetRing(void);

/* ---- Gfx ---- */
void AddPrim(void *ot, void *prim);
int ClearImage(Rect *rect, u8 r, u8 g, u8 b);
void ClearOTagR(u32 *ot, int length);
void DrawOTag(u32 *ot);
void DrawPrim(void *prim);
int DrawSync(int mode);
void * DrawSyncCallback(void (*cb)(void));
int FntLoad(int x, int y);
int FntOpen(int x, int y, int w, int h, int isbg, int n);
u16 GetClut(int x, int y);
int GetTPage(int tp, int abr, int x, int y);
int LoadClut(const u16 *clut, int x, int y);
void LoadImage(Rect *rect, void *data);
void PutDispEnv(void *env);
void PutDrawEnv(void *env);
int ResetGraph(int mode);
void SetDefDispEnv(void *env, int x, int y, int w, int h);
void SetDefDrawEnv(void *env, int x, int y, int w, int h);
void SetDispMask(int mask);
void SetDrawArea(void *p, Rect *r);
void SetDrawMode(void *prim, int dfe, int dtd, int tpage, void *tw);
void SetDrawTPage(void *p, int dfe, int dtd, int tpage);
void SetDumpFnt(int id);
void SetGraphDebug(int level);
void SetLineG3(void *prim);
void SetPolyFT4(void *prim);
void SetPolyG4(void *prim);
void SetSemiTrans(void *prim, int on);
void SetTexWindow(void *prim, Rect *r);
void SetTile(void *prim);
int StoreImage(Rect *rect, void *data);

/* ---- Gte ---- */
void ApplyMatrix(Matrix *m, const s16 *in, Vec3 *out);
void ApplyMatrixLV(void *m, Vec3 *in, void *out);
void ApplyMatrixSV(void *m, void *in, void *out);
void ApplyRotMatrix(s16 *v, s32 *out);
void ApplyRotMatrixLV(void *v, void *out);
void DpqColor(const u8 *v, s32 p, u8 *out);
void InitGeom(void);
void LoadAverage12(s32 *a, s32 *b, int pa, int pb, s32 *out);
void LoadAverageCol(u8 *a, u8 *b, int pa, int pb, u8 *out);
void MulMatrix(void *a, void *b);
void MulMatrix2(void *m0, void *m1);
void MulRotMatrix(Matrix *m);
void OuterProduct0(Vec3 *v0, Vec3 *v1, Vec3 *v2);
void PopMatrix(void);
void PushMatrix(void);
long RotNclip3(Ovl1SVec *v0, Ovl1SVec *v1, Ovl1SVec *v2, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *p, s32 *otz, s32 *flag);
long RotNclip4(Ovl1SVec *v0, Ovl1SVec *v1, Ovl1SVec *v2, Ovl1SVec *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *otz, s32 *flag);
long RotTransPers(void *v0, s32 *sxy, s32 *p, s32 *flag);
long RotTransPers4(void *v0, void *v1, void *v2, void *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
long RotTransSV(Ovl1SVec *v0, Ovl1SVec *v1, s32 *flag);
void ScaleMatrix(void *m, void *scale);
void ScaleMatrixL(Matrix *m, void *scale);
void SetBackColor(int r, int g, int b);
void SetFarColor(int r, int g, int b);
void SetFogNearFar(int near, int far, int scr);
void SetGeomOffset(s32 x, s32 y);
void SetGeomScreen(int h);
void SetRotMatrix(void *m);
void SetTransMatrix(void *m);
s32 SquareRoot0(s32 v);
void TransMatrix(void *m, void *t);
s32 VectorNormal(Vec3 *v0, Vec3 *v1);
void VectorNormalSS(const void *v0, void *v1);
int ratan2(int y, int x);

/* ---- Libc ---- */
int atol(const char *s);
int printf(const char *fmt, ...);
int putchar(int c);
int sprintf(char *dst, const char *fmt, ...);
int strcmp(const char *a, const char *b);
char * strcpy(char *dst, const char *src);
u32 strlen(const char *s);
int strncmp(const char *a, const char *b, int n);
char * strncpy(char *dst, const char *src, u32 n);
int tolower(int c);

/* ---- Mdec ---- */
void DecDCTReset(int mode);
void DecDCTin(void *data, int mode);
void DecDCTout(void *data, int size);
void DecDCToutCallback(DecoderCb cb);
void DecDCTvlc2(u32 *bs, u32 *out, void *table);
int DecDCTvlcBuild(void *buf);
void DecDCTvlcSize2(int size);

/* ---- Snd ---- */
void SpuClearReverbWorkArea(s32 mode);
s32 SpuFree(u32 addr);
s32 SpuGetKeyStatus(u32 mask);
void SpuInit(void);
void SpuInitMalloc(s32 num, char *top);
s32 SpuIsTransferCompleted(s32 mode);
s32 SpuMalloc(s32 size);
s32 SpuReserveReverbWorkArea(s32 on);
void SpuSetCommonAttr(SpuCommonAttr *attr);
void SpuSetKey(s32 onOff, u32 mask);
void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr);
s32 SpuSetReverb(s32 on);
void SpuSetReverbModeParam(SpuReverbAttr *attr);
void SpuSetReverbVoice(s32 onOff, u32 mask);
void SpuSetTransferMode(s32 mode);
u32 SpuSetTransferStartAddr(u32 addr);
void SpuSetVoiceAttr(SpuVoiceAttr *attr);
void SpuSetVoiceVolume(int voice, s16 left, s16 right);
void SpuStart(void);
u32 SpuWrite(u8 *data, u32 size);

/* ---- Sys ---- */
int DisableEvent(u32 ev);
int EnableEvent(u32 ev);
#ifdef PLATFORM_PC
void EnterCriticalSection(void) PLAT_LABEL("Plat_EnterCriticalSection");
void ExitCriticalSection(void) PLAT_LABEL("Plat_ExitCriticalSection");
#else
void EnterCriticalSection(void);
void ExitCriticalSection(void);
#endif
void FlushCache(void);
int GetRCnt(u32 spec);
void InitPAD(u8 *buf1, int len1, u8 *buf2, int len2);
u32 OpenEvent(u32 desc, int spec, int mode, void *func);
void ResetCallback(void);
void ResetRCnt(u32 arg);
int SetRCnt(u32 spec, u16 target, int mode);
u32 SetSp(u32 sp);
int SetVideoMode(int mode);
void StSetRing(void *ring, int size);
int StartPAD(void);
int StartRCnt(u32 spec);
int TestEvent(u32 event);
int VSync(int mode);
struct DIRENTRY * firstfile(const char *pattern, struct DIRENTRY *dir);
struct DIRENTRY * nextfile(struct DIRENTRY *dir);
int open(const char *name, int flags);
int read(int fd, void *buf, int n);
int write(int fd, const void *buf, int n);

#endif
