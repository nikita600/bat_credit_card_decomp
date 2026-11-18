/* Functions defined in src/reimpl/overlay1/plasma2.c. */
#ifndef OVERLAY1_PLASMA2_H
#define OVERLAY1_PLASMA2_H

#include "ovl1.h"

int ManhattanDistance(int x0, int y0, int x1, int y1);
u8 ReadPlasmaByte(u16 x, u16 y);
void WritePlasmaByte(u16 x, u16 y, u8 v);
int AverageColourBytes(u8 a, u8 b);
int GetPlasmaNoise(u32 n, int base);
void SubdividePlasma(int x0, int y0, int x1, int y1);
void GeneratePlasmaTexture(Ovl1Blit *b);
int StepPaletteAnimation(u16 *obj);
void RotatePalette(u8 *obj, int n);
void RotatePalette(u8 *obj, int n);
void SetupPlasmaEffect(u16 a, u16 b);
void SetPlasmaColourOffset(u16 a);
void BuildGradientPalette(Ovl1Grad *g);
void ClearPlasmaMap(void);

#endif
