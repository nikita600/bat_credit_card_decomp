/* PC backend: PS1 address words -> host pointers (32-bit host: the word holds the pointer). No libc. */
#include "reloc.h"

static void *ResolveFunc(u32 v, const FuncSpace *spaces, int nspaces)
{
    int s;

    for (s = 0; s < nspaces; s++) {
        int lo = 0;
        int hi = spaces[s].count - 1;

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

void *Data_ToHost(u32 ps1, const DataSpace *spaces, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        int k;

        if (ps1 < spaces[i].base || ps1 - spaces[i].base >= spaces[i].size) {
            continue;
        }
        for (k = 0; k < spaces[i].nstate; k++) {   /* a state variable is a separate C global, not part of the image */
            if (ps1 >= spaces[i].state[k].addr && ps1 - spaces[i].state[k].addr < spaces[i].state[k].size) {
                return (u8 *)spaces[i].state[k].host + (ps1 - spaces[i].state[k].addr);
            }
        }
        return spaces[i].obj + (ps1 - spaces[i].base);
    }
    return NULL;
}

int Reloc_Data(const RelocEntry *table, int count, const DataSpace *own, const DataSpace *targets, int ntargets)
{
    int i;
    int done = 0;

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
    int i;
    int done = 0;
    int bad = 0;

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
