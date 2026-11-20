/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800C604C-0x800C625C: hypothetical source file overlay2/worldgraph.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/worldgraph.h"
#include "overlay2/enemies.h"

// 0x800C604C
/* Adds the node number `id` to the four neighbour bytes (+0xA..+0xD, 0xFF = free) of the 16 byte graph node `e` unless it is
 * already listed. Returns 1 when the node is (now) listed, 0 when all four neighbour slots are taken. */
u32 AddGraphNeighbour(u32 id, u8 *e)
{
    u32 v = id & 0xFF;

    if (e[0xA] == v || e[0xB] == v || e[0xC] == v || e[0xD] == v) {
        return 1;
    }
    if (e[0xA] == 0xFF) {
        e[0xA] = id;
        return 1;
    }
    if (e[0xB] == 0xFF) {
        e[0xB] = id;
        return 1;
    }
    if (e[0xC] == 0xFF) {
        e[0xC] = id;
        return 1;
    }
    if (e[0xD] == 0xFF) {
        e[0xD] = id;
        return 1;
    }
    return 0;
}

// 0x800C60D4
/* Makes the node graph of a world object symmetric: every neighbour link a -> b is mirrored as b -> a (AddGraphNeighbour) for the
 * nodes 0.. (halfword 0x210) of the 16 byte node table at +0x244. */
void MakeNodeGraphSymmetric(MapObj *world)
{
    u32 i;
    u32 k;
    PathNode *e;

    if (world->nodeCount == 0) {
        return;
    }
    i = 0;
    do {
        e = P32_GET(world->nodes) + (i & 0xFF);
        for (k = 0; k < 4; k++) {
            if (e->link[k] != 0xFF) {
                AddGraphNeighbour(i & 0xFF, (u8 *)(P32_GET(world->nodes) + e->link[k]));
            }
        }
        i++;
    } while ((i & 0xFF) < world->nodeCount);
}

// 0x800C61D0
/* Sets up the world object after loading: builds the symmetric node graph (MakeNodeGraphSymmetric), clears SharedBossHitPoints / LastNumberedGraph,
 * runs UpdateLevelState, resets EnemyCounter to -1 and creates the enemies (CreateEnemyFromChunk) from the last record (halfword 0x212 =
 * count) down to the first. */
void InitWorldAfterLoad(MapObj *world)
{
    s32 idx;

    MakeNodeGraphSymmetric(world);
    SharedBossHitPoints = 0;
    P32_SET(LastNumberedGraph, NULL);
    UpdateLevelState();
    idx = world->enemyCount;
    EnemyCounter = -1;
    if ((s16)idx > 0) {
        do {
            idx = idx - 1;
            CreateEnemyFromChunk(P32_GET(ObjectQueue), world, idx & 0xFFFF);
        } while ((s16)idx > 0);
    }
}
