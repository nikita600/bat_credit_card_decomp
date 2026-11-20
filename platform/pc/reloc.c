/* PC backend: PS1 address words -> host pointers (32-bit host: the word holds the pointer). No libc. */
#include "reloc.h"

static void *Resolve(u32 v, const RelocSpace *spaces, int nspaces)
{
    int s, lo, hi;

    for (s = 0; s < nspaces; s++) {
        const RelocSpace *sp = &spaces[s];

        lo = 0;
        hi = sp->count - 1;
        while (lo <= hi) {                                   /* last object with addr <= v */
            int mid = (lo + hi) / 2;

            if (sp->objs[mid].addr <= v) {
                lo = mid + 1;
            } else {
                hi = mid - 1;
            }
        }
        if (hi >= 0 && v - sp->objs[hi].addr < sp->objs[hi].size) {
            return (u8 *)sp->objs[hi].host + (v - sp->objs[hi].addr);
        }
        if (sp->image != NULL && v >= sp->base && v - sp->base < sp->length) {
            return (void *)(sp->image + (v - sp->base));
        }
    }
    return NULL;
}

int Reloc_Apply(const RelocEntry *table, int count, const RelocSpace *spaces, int nspaces, int *unresolved)
{
    int i, done = 0, bad = 0;

    for (i = 0; i < count; i++) {
        u32 *word = (u32 *)((u8 *)table[i].var + table[i].offset);
        void *p = Resolve(*word, spaces, nspaces);

        if (p == NULL) {
            bad++;
            continue;
        }
        *word = (u32)(unsigned long)p;
        done++;
    }
    if (unresolved != NULL) {
        *unresolved = bad;
    }
    return done;
}

static void *ResolveFunc(u32 v, const FuncSpace *spaces, int nspaces)
{
    int s;

    for (s = 0; s < nspaces; s++) {
        int lo = 0, hi = spaces[s].count - 1;

        while (lo <= hi) {
            int mid = (lo + hi) / 2;

            if (spaces[s].funcs[mid].addr == v) {
                return spaces[s].funcs[mid].host;
            }
            if (spaces[s].funcs[mid].addr < v) {
                lo = mid + 1;
            } else {
                hi = mid - 1;
            }
        }
    }
    return NULL;
}

int Reloc_ApplyFuncs(const RelocEntry *table, int count, const FuncSpace *spaces, int nspaces, int *unresolved)
{
    int i, done = 0, bad = 0;

    for (i = 0; i < count; i++) {
        u32 *word = (u32 *)((u8 *)table[i].var + table[i].offset);
        void *p = ResolveFunc(*word, spaces, nspaces);

        if (p == NULL) {
            bad++;
            continue;
        }
        *word = (u32)(unsigned long)p;
        done++;
    }
    if (unresolved != NULL) {
        *unresolved = bad;
    }
    return done;
}

void *Data_ToHost(u32 ps1, const DataSpace *spaces, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        if (ps1 >= spaces[i].base && ps1 - spaces[i].base < spaces[i].size) {
            return spaces[i].obj + (ps1 - spaces[i].base);
        }
    }
    return NULL;
}

int Reloc_Data(const RelocEntry *table, int count, const DataSpace *own, const DataSpace *targets, int ntargets)
{
    int i, done = 0;

    for (i = 0; i < count; i++) {
        u32 a = (u32)(unsigned long)table[i].var;
        u32 *word;
        void *p;

        if (a < own->base || a - own->base >= own->size) {
            continue;
        }
        word = (u32 *)(own->obj + (a - own->base));
        p = Data_ToHost(*word, targets, ntargets);
        if (p != NULL) {
            *word = (u32)(unsigned long)p;
            done++;
        }
    }
    return done;
}

int Reloc_Funcs(const RelocEntry *table, int count, const DataSpace *own, const FuncSpace *spaces, int nspaces, int *unresolved)
{
    int i, done = 0, bad = 0;

    for (i = 0; i < count; i++) {
        u32 a = (u32)(unsigned long)table[i].var;
        u32 *word;
        void *p;

        if (a < own->base || a - own->base >= own->size) {
            bad++;
            continue;
        }
        word = (u32 *)(own->obj + (a - own->base));
        p = ResolveFunc(*word, spaces, nspaces);
        if (p == NULL) {
            bad++;
            continue;
        }
        *word = (u32)(unsigned long)p;
        done++;
    }
    if (unresolved != NULL) {
        *unresolved = bad;
    }
    return done;
}
