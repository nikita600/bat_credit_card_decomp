#ifndef OVL2_H
#define OVL2_H
/* Data, types and prototypes of OVERLAY2 (the game itself: player, enemies, cameras, vehicle, clues, ...); all of its data
 * lies outside the gp window. */
#include "game.h"
#include "core/slots.h"

#define FLD32(p, off) (*(u32 *)((u8 *)(p) + (off)))
#define FLD16(p, off) (*(u16 *)((u8 *)(p) + (off)))
#define DEF8(def, off) (*(u8 *)((u8 *)(def) + (off)))
/* Pushes a word on the state stack of an Fsm. */
#define PUSHW(f, v) (*(u32 *)&(f)->stack[(f)->sp++] = (u32)(v))
#define ENEMY_LEVEL_REC(i) ((EnemyLevelRec *)(EnemyRecordTable + (i) * 210))
#define PIECE_SCRIPT(p, n) ((u16 *)((MapObj *)(p))->recs[n])
#define PIECE_ANIMS(p) ((AnimRec *)((MapObj *)(p))->anims)
#define EVS(f) ((EvScript *)(f)->obj)

/* Entry of the pickup table of a map piece (MapObj.pickups, 20 bytes). */
typedef struct PickupEnt {
    u32 fileSlot;                /* 0x00: space of the run time slot pointer in the file; the pointer is PICKUP_SLOT: the pickup's state machine */
    /* 0x04: position inside the map block */
    u16 x;
    u16 z;
    u8 b08;                      /* 0x08 */
    u8 kind;                     /* 0x09: index into PickupStateFunctions, 2 = created later */
    u8 active;                   /* 0x0A: >= 0x80 = active */
    u8 flags;                    /* 0x0B: bit 6 = hangs below the ceiling */
    u8 script;                   /* 0x0C: script started when it is picked up */
    /* 0x0D: mission progress window (IsInMissionProgressWindow) */
    u8 prog0;
    u8 prog1;
    u8 id;                       /* 0x0F: pickup id for ApplyPickupToPlayer */
    u16 model;                   /* 0x10: model number */
    u16 amount;                  /* 0x12 */
} PickupEnt;
_Static_assert(sizeof(PickupEnt) == 20, "PickupEnt is a file record");
#ifdef BAT_ORIGINAL_LAYOUT
#define PICKUP_SLOT(rec) RECORD_SLOT(rec)
#else
#define PICKUP_SLOT(rec) (*MapRecordSlot(MAP_REC_PICKUP, (rec)))
#endif

/* Request / result blocks of MoveActorSimpleNonRotNonCollide (0x24 and 0x18 bytes). */
typedef struct MoveReq {
    s32 height;
    s32 y;
    s32 step;                     /* 0x200 */
    s32 maxDrop;                     /* ONE * 16 */
    s16 radius;
    s16 kind;
    s16 mode;
    u16 pad16;
    s32 objMask;
    void *owner;                   /* 0x1C: the owner (ignored when an obstacle is the same) */
    const u8 *tile;               /* 0x20: block record the mover itself stands on */
} MoveReq;


/* Spawn record of an enemy (0x24 bytes, in the table behind the world object; EnemyObj.data points to it). */
typedef struct EnemyRec {
    u32 fileSlot;                /* 0x00: space of the run time slot pointer in the file; the pointer is ENEMY_SLOT: the state machine of the spawned enemy */
    u16 x;          /* 0x04 */
    u16 z;          /* 0x06 */
    u8 b08;           /* 0x08 */
    u8 power;           /* 0x09 */
    u8 facing;           /* 0x0A */
    u8 from;           /* 0x0B */
    u8 event;                      /* 0x0C */
    u8 kind;           /* 0x0D */
    u8 pad0E[2];
    u16 range;          /* 0x10 */
    u16 unused12;          /* 0x12 */
    u16 model;                     /* 0x14 */
    u16 flags;          /* 0x16 */
    u16 hp;                     /* 0x18 */
    union {
        u16 type;
        u8 b1A;
    };  /* 0x1A */
    u16 len;          /* 0x1C */
    u16 weapon;                     /* 0x1E */
    u8 b20;                      /* 0x20: health percentage (0 = 100) */
    u8 pad21[3];
} EnemyRec;
_Static_assert(sizeof(EnemyRec) == 36, "EnemyRec is a file record");
#ifdef BAT_ORIGINAL_LAYOUT
#define ENEMY_SLOT(rec) RECORD_SLOT(rec)
#else
#define ENEMY_SLOT(rec) (*MapRecordSlot(MAP_REC_ENEMY, (rec)))
#endif

/* An enemy object (enemies.c): the first 0x30 bytes are laid out like Actor, but 0x34 differs (a pointer to the kind
 * record). Only the fields used so far. */
#pragma pack(push, 4)
typedef struct EnemyObj {
    /* 0x00: position, as Actor */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[4];
    u16 rotX;          /* 0x10 */
    u16 rotY;          /* 0x12 */
    u16 rotZ;          /* 0x14 */
    u8 pad16[2];
    u16 velX;          /* 0x18 */
    u16 velY;          /* 0x1A */
    u16 velZ;          /* 0x1C */
    u8 pad1E[2];
    u16 pushX;          /* 0x20 */
    u16 pushY;          /* 0x22 */
    u16 pushZ;          /* 0x24 */
    u8 pad26[2];
    u16 cell;          /* 0x28 */
    u16 prevCell;          /* 0x2A */
    void *map;       /* 0x2C */
    struct TileRec *tile;          /* 0x30 */
    struct EnemyRec *data;             /* 0x34: kind record */
    union {
        void *block;       /* 0x38 */
        struct MocapObj *mocap;   /* the enemy's mocap block (the same pointer) */
    };
    void *model;       /* 0x3C */
    u8 pad40[2];
    u16 kind;          /* 0x42 */
    u8 pad44[6];
    OBJ_WIDE(1);
    s16 turnSpeed;          /* 0x4A */
    OBJ_WIDE(1);
    s32 dist;          /* 0x4C */
    OBJ_WIDE(1);
    s16 goalAngle;          /* 0x50 */
    u16 targetAngle;          /* 0x52 */
    OBJ_WIDE(1);
    u8 prevNode;           /* 0x54 */
    u8 node;           /* 0x55 */
    u8 counter;           /* 0x56 */
    u8 action;           /* 0x57 */
    u32 stateFlags;          /* 0x58 */
    OBJ_WIDE(1);
    u16 maxHp;          /* 0x5C */
    s16 anim;          /* 0x5E */
    s16 pathCell;          /* 0x60 */
    u16 bossSavedState;          /* 0x62 */
    OBJ_WIDE(1);
    u8 step;           /* 0x64 */
    u8 timerC;           /* 0x65 */
    u16 savedState;          /* 0x66 */
    OBJ_WIDE(1);
    u16 savedAction;          /* 0x68 */
    u8 pad6A[2];
    OBJ_WIDE(1);
    u32 fromX;          /* 0x6C */
    OBJ_WIDE(1);
    u32 fromY;          /* 0x70 */
    u32 fromZ;          /* 0x74 */
    u8 pad78[4];
    s16 knockX;          /* 0x7C */
    u16 knockY;          /* 0x7E */
    s16 knockZ;          /* 0x80 */
    u8 pad82[2];
    s16 curAnim;          /* 0x84 */
    u16 f86;          /* 0x86 */
    struct Actor *stateWord;          /* 0x88 */
    struct Actor *lastStateWord;      /* 0x8C */
    union {
        u16 moveCode;
        MoveOut move;
    };   /* 0x90: result of MoveEnemyActor */
    u8 padA8[4];
    u16 alert;          /* 0xAC */
    u16 fxOffX;         /* 0xAE: offset vector (x, y, z) handed to SpawnMovingShapeEffect, set by records with flag 0x40 (probably) */
    u16 fxOffY;          /* 0xB0 */
    u16 fxOffZ;          /* 0xB2 */
    u8 padB4[2];
    u16 timerA;          /* 0xB6 */
    u16 timerB;          /* 0xB8 */
    u8 padBA[6];
} EnemyObj;
#pragma pack(pop)

/* Object of a class 0x900 slot (VisibleObjectList): the first 0x30 bytes are laid out like Actor, 0x34 is its model entry. */
#pragma pack(push, 4)
typedef struct PropObj {
    /* 0x00 */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[4];
    /* 0x10 */
    s16 rotX;
    s16 rotY;
    s16 rotZ;
    u16 pad16;
    /* 0x18: speeds, all 0 while it stands still */
    s16 velX;
    s16 velY;
    s16 velZ;
    u8 pad1E[0x16];
    OBJ_WIDE(2);
    struct ModelEntry *model;    /* 0x34 */
} PropObj;
#pragma pack(pop)

/* Object of a class 0x300 / 0x1900 / 0x1A00 slot (map actor): record at 0x34, model entry at 0x38. */
#pragma pack(push, 4)
typedef struct MapActorObj {
    /* 0x00 */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[0x28];
    OBJ_WIDE(2);
    struct FsmParams *params;           /* 0x34: the 28 byte actor record (b9 bit 3 = ...) */
    struct ModelEntry *model;    /* 0x38 */
} MapActorObj;
#pragma pack(pop)

/* An object with a model pointer and three hit points (enemies, vehicles); only what the hit tests read. */
#pragma pack(push, 4)
typedef struct HitObj {
    u8 pad00[0x34];
    OBJ_WIDE(2);
    const struct ModelEntry *model;     /* 0x34: model entry (bound[0] = width, bound[1] = height) */
    u8 pad38[0x48 - 0x38];
    OBJ_WIDE(3);
    Vec3 pts[9];                 /* 0x48: nine points (stride 0x10); the last three (0xA8) are the hit points */
    OBJ_WIDE(2);
    OBJ_WIDE(10);
    u8 padD8[0xF2 - 0xD8];
    OBJ_WIDE(1);
    u16 fF2;                     /* 0xF2 */
} HitObj;
#pragma pack(pop)

/* One combo move of an actor kind. */
typedef struct ComboRec {
    u8 type;                     /* 0x00: 1 = animation, 2 = pair from ComboStepTables */
    u8 minB88;                   /* 0x01: minimum value of Actor.b88 */
    u16 id;                      /* 0x02: animation number / table number */
    u16 turnSpeed;                     /* 0x04: value handed to Actor.turnSpeed */
    u8 len;                      /* 0x06: number of keys / steps */
    const u8 *keys;
} ComboRec;

/* ---- event / trigger records (text_800BED5C; EventRecord and EventGroup are in game.h) ---- */
typedef struct EvPos {
    u8 x;
    u8 y;
    u16 w;
} EvPos;   /* 4 byte records of EventPositions */

/* ---- text_800C0530: info screen (cursor, hint text) and the path node graph ---- */
/* A hint record (54 bytes, table HintRecords): a text index and two sprite entries. */
typedef struct HintRec {
    u16 text;                     /* 0x00: text index into TextStrings, 0 = none */
    u8 pad02[0x16 - 0x02];
    struct HintEnt {
        u16 id;                  /* 0x16: sprite id, 0 = none */
        /* 0x18 */
        s16 x;
        s16 y;
        u16 w;                   /* 0x1C */
    } ent[2];
    u8 pad26[0x36 - 0x26];
} HintRec;



/* 12 byte record per kind of a map object (MapObjectKindRecords). */
typedef struct KindRec {
    u8 b00;
    u8 pad01[3];
    u32 w04;
    u32 w08;
} KindRec;

/* A node of a path graph (16 bytes): four links to other nodes (0xFF = none), a mark byte and a visit counter. */
typedef struct PathNode {
    /* 0x00: position in the cell (15 bit fixed point) */
    s32 x;
    s32 z;
    u8 pad08[2];
    u8 link[4];                  /* 0x0A */
    u8 b0E;                      /* 0x0E: 0xFF = unused */
    u8 b0F;                      /* 0x0F: bit 7 = side, low bits = step number */
} PathNode;

/* ---- ovl2_text_800A6388: option / debug menu, saved settings, camera block ---- */
/* Camera block (request of the camera file slots, 0x8C bytes); only the fields used so far. */
/* One fixed camera view of a map object (6 bytes, CameraViewTable.views). */
typedef struct CameraView {
    /* 0x00: position in cell units (x, z << 7, y << 5) */
    u8 x;
    u8 z;
    u8 y;
    u8 dirMask;                  /* 0x03: bit (7 - yaw sector of the actor) = this view is used from that side */
    u8 flags;                    /* 0x04: 0x80 = angles come from the camera follow code, 0x40 = cut to it, low 5 bits = yaw step */
    u8 pitch;                    /* 0x05: pitch step (0x80 = level) */
} CameraView;

/* Table behind MapObj.views: per camera mode the first view and the number of views. */
typedef struct CameraViewTable {
    u8 first[0x40];              /* 0x00: index of the first view of the mode */
    u8 count[0x40];              /* 0x40: number of views of the mode */
    CameraView views[1];         /* 0x80 */
} CameraViewTable;

/* Speed / step record of MoveCameraBySpeed. */
typedef struct CamStep {
    /* 0x00 */
    s16 x;
    s16 y;
    s16 z;
    u16 flags;                   /* 0x06: direction flags 0x1000 / 0x100 (x), 1 / 0x10 (z) */
} CamStep;

#pragma pack(push, 4)
typedef struct CameraBlock {
    /* 0x00 */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[4];
    /* 0x10: rotation */
    u16 rotX;
    u16 rotY;
    u16 rotZ;
    u16 pad16;
    /* 0x18 */
    s16 velX;
    s16 velY;
    s16 velZ;
    u8 pad1E[0x28 - 0x1E];
    /* 0x28: -1 at reset */
    s16 cell;
    s16 prevCell;
    /* 0x2C */
    struct MapObj *map;
    struct TileRec *tile;
    struct Actor *target;
    const struct CameraView *view;       /* 0x38: the view in use (NULL = none) */
    /* 0x3C: second rotation */
    u16 rot2X;
    u16 rot2Y;
    OBJ_WIDE(1);
    u16 rot2Z;
    u16 pad42;
    /* 0x44 */
    s32 goalX;
    OBJ_WIDE(1);
    s32 goalY;
    OBJ_WIDE(1);
    s32 goalZ;
    OBJ_WIDE(1);
    u8 pad50[4];
    OBJ_WIDE(1);
    /* 0x54 */
    s32 savedX;
    s32 savedY;
    OBJ_WIDE(1);
    s32 savedZ;
    u32 flags;                     /* 0x60: flag bits */
    OBJ_WIDE(1);
    u32 targetDist;                     /* 0x64 */
    OBJ_WIDE(1);
    /* 0x68 */
    s16 aimX;
    s16 aimY;
    OBJ_WIDE(1);
    s16 aimZ;
    /* 0x6E: rotation speed */
    s16 rotSpeedX;
    OBJ_WIDE(1);
    s16 rotSpeedY;
    s16 rotSpeedZ;
    u8 pad74[6];
    /* 0x7A */
    s16 shakeX;
    s16 shakeY;
    s16 shakeZ;
    /* 0x80 */
    s16 rollWave;
    s16 waveStep;
    u16 savedMode;                     /* 0x84: 0x100 at reset */
    /* 0x86: current mode (0x40 at reset), 0x88: override (0 = none) */
    u16 mode;
    u16 override;
    OBJ_WIDE(1);
} CameraBlock;
#pragma pack(pop)

typedef void (*PauseDrawFn)(const char *label, int value);
typedef int (*PauseInitFn)(int value);

/* A debug menu line and its current selection. */
typedef struct PauseEnt {
    const char *const *label;
    PauseDrawFn draw;
    PauseInitFn init;
    s32 cur;
    s32 prev;
    s32 min;
    s32 max;
} PauseEnt;

/* ---- moving platforms / lifts (overlay2/vehicle.c) ---- */
/* Entry of the platform table of a map object (MapObj.plats, 20 bytes). */
typedef struct PlatEnt {
    u32 fileSlot;                /* 0x00: space of the run time slot pointer in the file; the pointer is PLAT_SLOT: the PlatformState slot */
    /* 0x04: start position inside the map block (low bits of the world position) */
    u16 x;
    u16 z;
    /* 0x08: lower and upper height */
    u16 lo;
    u16 hi;
    /* 0x0C: block size in cells (x, z) */
    u8 bx;
    u8 bz;
    u8 dmg;                      /* 0x0E: damage argument of ApplyHit */
    u8 flags;                    /* 0x0F: 1 = hits, 0x40 = carries the player, bit 5 = argument of MarkMapCellBlock */
    u8 counter;                  /* 0x10: event counter */
    u8 model;                    /* 0x11: model number - 0x160, 0xFF = none */
    u8 speedIdx;                 /* 0x12: index into PlatformSpeeds for speed kind 0 */
    u8 height;                   /* 0x13: start height in units of 32 */
} PlatEnt;
_Static_assert(sizeof(PlatEnt) == 20, "PlatEnt is a file record");
#ifdef BAT_ORIGINAL_LAYOUT
#define PLAT_SLOT(rec) RECORD_SLOT(rec)
#else
#define PLAT_SLOT(rec) (*MapRecordSlot(MAP_REC_PLAT, (rec)))
#endif

/* The object of a platform (FileSlot.obj / request of the PlatformState slot). It starts like an Actor. */
#pragma pack(push, 4)
typedef struct PlatObj {
    /* 0x00 */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[4];
    /* 0x10 */
    s16 rotX;
    s16 rotY;
    s16 rotZ;
    u16 pad16;
    s16 unused18;                     /* 0x18 */
    s16 speed;                   /* 0x1A: vertical speed */
    s16 unused1C;                     /* 0x1C */
    u16 pad1E;
    /* 0x20 */
    s16 pushX;
    s16 pushY;
    s16 pushZ;
    u16 pad26;
    /* 0x28 */
    s16 cell;
    s16 prevCell;
    struct MapObj *map;                 /* 0x2C: the map object the platform belongs to */
    struct TileRec *tile;
    struct PlatEnt *ent;                /* 0x34 */
    struct TileRec *rec;                /* 0x38: map block record under the platform */
    u8 pad3C[2];
    u8 snd[2];                   /* 0x3E: sound slot (ClearSoundSlot / PlaySoundAtSource) */
    OBJ_WIDE(1);
    s32 target;                  /* 0x40: target height */
} PlatObj;
#pragma pack(pop)

/* Record of VehicleKindRecords (32 bytes, one per vehicle / passer-by kind): copied into the vehicle block at spawn. */
typedef struct VehKind {
    /* 0x00: the two values for Vehicle.sideLimitA / fFC (lateral speed limits) */
    s32 w00;
    s32 w04;
    /* 0x08: friction factors (Vehicle.frictionA / f102) */
    u16 frictionA;
    u16 frictionB;
    u16 maxSteer;                     /* 0x0C */
    u16 model;                   /* 0x0E: model number (also Vehicle.model) */
    u16 speedLimit;                     /* 0x10 */
    s16 speed;                     /* 0x12: speed */
    /* 0x14 */
    u16 unused14;
    u16 fwdLimit;
    u16 backLimit;
    u16 weight;
    u16 hp;
    u8 pad1E[2];
} VehKind;

/* Init record of a vehicle spawner (8 bytes) and the spawner's object (VehicleSpawnerState). */
typedef struct SpawnerRec {
    /* 0x00: range of the delay between two spawns (random in [lo, hi)) */
    u16 lo;
    u16 hi;
    /* 0x04 */
    u8 b04;
    u8 b05;
    u8 pad06[2];
} SpawnerRec;

typedef struct SpawnerObj {
    /* 0x00 */
    u16 lo;
    u16 hi;
    /* 0x04 */
    u8 b04;
    u8 b05;
    u8 b06;
    u8 b07;
    u8 b08;                      /* 0x08: 10 */
    u8 budget;                   /* 0x09: how many more heavy vehicles may be spawned */
    u16 timer;                   /* 0x0A: refills budget when it runs out */
    u16 wait;                    /* 0x0C: frames until the next spawn */
} SpawnerObj;

/* ---- ovl2 cape.c: the cloth / cape object of the player ---- */

/* Hit / contact record handed to NotifyPlayerOfSlotTarget (a MoveOut also starts like this: kind at 0, the obstacle at 8). */
#pragma pack(push, 4)
typedef struct ContactRec {
    u16 kind;                    /* 0x00: 0xA = contact with a target */
    u16 pad;
    const struct TileRec *tile;   /* 0x04: as MoveOut.tile */
    struct FileSlot *who;               /* 0x08: the slot that was touched */
} ContactRec;
#pragma pack(pop)

/* Object of the slot at the head of HitTimerSlotList: live counters of the vehicle spawner (byte 7 for kind 1, byte 6 for the rest). */
typedef struct HitTimerObj {
    u8 pad00[6];
    /* 0x06 */
    u8 count6;
    u8 count7;
} HitTimerObj;

struct AnimRec;

typedef struct SVec {
    s16 vx;
    s16 vy;
    s16 vz;
    s16 pad;
} SVec;     /* PsyQ SVECTOR */

typedef struct VehicleSpawn {                /* rows of VehicleSpawnRows (4 bytes) */
    u16 kind;
    u8 mode;
    u8 pad3;
} VehicleSpawn;

/* Commands and execution state for a player combo script. */
typedef struct ScriptRec {
    u16 cmd[10];                 /* A first command of 0x600 ends the table. */
    const u16 *pc;
    const u16 *loop;
    u16 wait;
} ScriptRec;

typedef void (*ScriptFn)(Actor *actor, Actor *source, Fsm *slot);


/* effect particle (0x2C bytes) of the player slide / landing dust */
typedef struct Particle {
    union {
        struct {
        s16 x;
        s16 y;
        s16 z;
        u16 tpage;
    };
        s16 vx[4];
    };   /* 0x00: offset from the owner; quad particles: x of the 4 corners */
    union {
        struct {
        u16 angX;
        u16 angY;
        u16 angZ;
        u16 angY2;
    };
        s16 vy[4];
    }; /* 0x08: angles (sprites) / y of the 4 corners (quads) */
    union {
        struct {
        s16 w;
        s16 h;
        u16 w2;
        u16 h2;
    };
        s16 vz[4];
    }; /* 0x10: sizes (sprites) / z of the 4 corners (quads) */
    /* 0x18 */
    u8 r;
    u8 g;
    u8 b;
    u8 pad1B;
    /* 0x1C */
    s16 velX;
    s16 velY;
    s16 velZ;
    u16 phase;                     /* 0x22 */
    struct Particle *next;        /* 0x24 */
    /* 0x28 */
    u8 b28;
    u8 b29;
    u16 flags;                   /* 0x2A: bit 2 = started */
} Particle;

/* One record of EnemyRecordTable (210 bytes), picked by EnemyRec.type. */
typedef struct RingEntry {       /* 4 bytes, set up by InitRingEntry */
    u8 b0;
    u8 b1;
    u8 b2;
    u8 b3;
} RingEntry;

typedef struct EnemyLevelRec {
    u8 dmgPct[3];                /* 0x00: damage percentage in 1/128 steps for hit types 0, 1, 2 */
    u8 pad03;
    RingEntry ring04;            /* 0x04 */
    u8 pad08[0x30 - 0x08];
    u8 mark;                     /* 0x30: marker value (0x27 / 0x39 are looked for) */
    u8 pad31[0x3E - 0x31];
    RingEntry ring3E;            /* 0x3E */
    u8 pad42[0x4C - 0x42];
    RingEntry ring4C;            /* 0x4C */
    u8 pad50[0x84 - 0x50];
    RingEntry ring84;            /* 0x84 */
    u8 pad88[0x8C - 0x88];
    u16 vals[35];                /* 0x8C: halfword values (see DefaultEnemyValues) */
} EnemyLevelRec;

typedef s8 (*EnemyCmp)(u32 a, u32 b);

/* The level data area: the minimap buffer (32 x 32 cells of 2 bits = 8 halfwords per row) lies 0x9800 bytes into it. */
typedef struct LevelDataArea {
    u8 pad00[0x9800];
    u16 minimap[32 * 8];         /* 0x9800 */
} LevelDataArea;

/* ---- text_8009B620: screen flashes, minimap, HUD (OVERLAY2 0x8009B620-0x800A4600) ---- */
/* One screen flash / colour fade record (20 bytes, table FlashRecords): random colour ranges and a timer. */
typedef struct FlashRec {
    /* 0x00: current colour */
    u8 r;
    u8 g;
    u8 b;
    u8 pad03;
    /* 0x04: position and flags (0x4000 = ...) when the record is used as a text box */
    u16 x;
    u16 y;
    u16 flags;
    s16 timer;                   /* 0x0A: frames left, negative = unused */
    s16 count;                   /* 0x0C: number of fills left */
    /* 0x0E */
    u8 rLo;
    u8 rHi;
    /* 0x10 */
    u8 bLo;
    u8 bHi;
    /* 0x12 */
    u8 gLo;
    u8 gHi;
} FlashRec;

typedef void (*MapScrollCb)(void);


typedef struct HudLine {
    u16 text;
    u16 pad;
    const u8 *rgb;
} HudLine;

typedef int (*GameCmdFn)(const ScriptCmd *cmd, Fsm *f);


/* Descriptor of a particle emitter (34 bytes, table EmitterDescriptors). */
typedef struct EmitterDesc {
    s16 tex;                     /* 0x00: texture record index */
    u16 flags;                   /* 0x02: 2 = position spread, 4 = random angle, 8 / 0x80 = texture page variant, 0x10 / 0x20 / 0x40 = random velocity x / y / z, 0x100 = flare */
    s16 count;                   /* 0x04: number of spawn intervals the emitter runs */
    s16 interval;                /* 0x06: frames between two particles */
    u16 phase;                   /* 0x08: mask of the random start phase */
    u16 life;                    /* 0x0A: particle lifetime */
    /* 0x0C: size growth per frame */
    u16 growW;
    u16 growH;
    s16 size;                    /* 0x10: start size */
    union {
        u16 sound;
        u8 soundId;
    };   /* 0x12: ambient sound / effect id (0 = none) */
    /* 0x14: start colour */
    u8 r;
    u8 g;
    u8 b;
    u8 pad17;
    /* 0x18: colour decrease per frame */
    u8 fadeR;
    u8 fadeG;
    u8 fadeB;
    u8 pad1B;
    /* 0x1C: velocity */
    s16 vx;
    s16 vy;
    s16 vz;
} EmitterDesc;

/* Fsm.obj of ParticleEmitterState. */
#pragma pack(push, 4)
typedef struct ParticleEmitterObj {
    /* 0x00 */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[0x28];
    OBJ_WIDE(2);
    s16 desc;                    /* 0x34: index into EmitterDescriptors */
    u8 pad36[2];
    OBJ_WIDE(1);
    struct TexRect *tex;                /* 0x38: texture records of page 6 */
    s32 count;                   /* 0x3C: remaining spawn intervals */
    OBJ_WIDE(1);
    s32 timer;                   /* 0x40: frames to the next particle */
    s32 interval;                /* 0x44 */
    OBJ_WIDE(1);
    u8 pad48[0x10];
    OBJ_WIDE(3);
    struct Particle *list;              /* 0x58 */
} ParticleEmitterObj;
#pragma pack(pop)

/* Fsm.obj of MapParticleEmitterState (its FsmParams record is at 0x34). */
#pragma pack(push, 4)
typedef struct MapEmitterObj {
    /* 0x00 */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[0x1E];
    s16 slot;                    /* 0x2A: index into the overlay model slot words */
    u8 pad2C[8];
    OBJ_WIDE(2);
    struct FsmParams *rec;              /* 0x34: b10 = descriptor index, b13 = energy, h1A = spawn interval */
    u8 pad38[4];
    OBJ_WIDE(1);
    s16 snd;                     /* 0x3C: sound slot, -1 = none */
    s16 timer;                   /* 0x3E: frames to the next particle */
    OBJ_WIDE(1);
    u8 pad40[8];
    OBJ_WIDE(1);
    struct Particle *list;              /* 0x48 */
} MapEmitterObj;
#pragma pack(pop)

/* Object of DebrisCloudState: texture records at 0x38, or the map unit whose texture pages hold them at 0x50. */

#pragma pack(push, 4)
typedef struct QuadObj {
    /* 0x00 */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[0x2C];
    OBJ_WIDE(3);
    struct TexRect *rec;                /* 0x38: texture record array, NULL = take it from `model` */
    u8 pad3C[0x10];
    OBJ_WIDE(3);
    ParticleFn fn;       /* 0x4C: particle function of the cloud */
    MapUnit *unit;                      /* 0x50 */
    u8 pad54[4];
    struct Particle *list;              /* 0x58 */
} QuadObj;
#pragma pack(pop)

/* Descriptor of a smoke / dust emitter (8 bytes, table SmokeEmitterDescriptors). */
typedef struct SmokeDesc {
    ParticleFn fn;       /* 0x00: particle function */
    u8 count;                    /* 0x04: number of intervals the emitter runs */
    u8 interval;                 /* 0x05: frames between two bursts */
    union {
        u16 sound;
        u8 soundId;
    };   /* 0x06: ambient effect id (0 = none) */
} SmokeDesc;

/* Fsm.obj of SmokeEmitterState. */
#pragma pack(push, 4)
typedef struct SmokeEmitterObj {
    /* 0x00 */
    s32 x;
    s32 y;
    s32 z;
    u8 pad0C[0x28];
    OBJ_WIDE(2);
    s16 desc;                    /* 0x34: index into SmokeEmitterDescriptors (0x4C.. selects the burst size) */
    u8 pad36[2];
    OBJ_WIDE(1);
    struct TexRect *tex;                /* 0x38 */
    s32 count;                   /* 0x3C */
    OBJ_WIDE(1);
    s32 timer;                   /* 0x40 */
    s32 interval;                /* 0x44 */
    OBJ_WIDE(1);
    u8 pad48[4];
    OBJ_WIDE(1);
    u32 snd;                     /* 0x4C: non-zero while the ambient sound plays */
    OBJ_WIDE(1);
    u8 pad50[8];
    OBJ_WIDE(1);
    struct Particle *list;              /* 0x58 */
} SmokeEmitterObj;
#pragma pack(pop)

/* One segment of the weapon trail ring buffer (32 bytes, TrailBuffer): from a[] to b[], live != 0 while it is drawn. */
typedef struct TrailSeg {
    s32 a[3];                    /* 0x00 */
    s32 live;                    /* 0x0C */
    s32 b[3];                    /* 0x10 */
    s32 pad1C;
} TrailSeg;

GVAR_FAR(u32, SavedFrameState);          /* frame state saved by SaveFrameState (NextMemorySerial) */
GVAR_FAR(s32, CachedBlockX);          /* cache of LookupCachedObjectRecord: block of the last lookup (x, z) */
GVAR_FAR(s32, CachedBlockZ);
GVAR_FAR(struct TileRec *, CachedObjectRecord);          /* cached result */
GVAR_FAR(u16, PickupDelay);
GVAR_FAR(u16, PlayerActionDelay);
GVAR_FAR(s16, PushActorLocalInit, []);        /* initial value of the local offset triple of PushActorFromMapEdge */
GVAR_FAR(const u8, MoveActorSimpleNonRotNonCollideName, []);
/* ---- ovl2_gamep1: game play handlers ---- */
GVAR_FAR(char, GamePlaySourceName, []);       /* file name for asserts of the game play code */
GVAR_FAR(const MovieDesc, MovieDescA);
GVAR_FAR(const MovieDesc, MovieDescC);
GVAR_FAR(u16, GameMessageGeneration);
GVAR_FAR(u16, PadRecordActive);
GVAR_FAR(IffChunkDef, GameFileHandlers, []);
GVAR_FAR(u16, CurrentSceneId);          /* id of the current level / scene */
GVAR_FAR(u16, PauseCountdown);          /* pause countdown */
GVAR_FAR(u8, GameSfxTag, []);
GVAR_FAR(u8, GameAscbName, []);
GVAR_FAR(u8, GameAsctName, []);
GVAR_FAR(u8, StartChunkName, []);
GVAR_FAR(u8, PikmChunkName, []);
GVAR_FAR(TexRecord, GameTexSetRecords7, []);
GVAR_FAR(TexRecord, GameTexSetRecords6, []);
GVAR_FAR(TexRecord, GameTexSetRecords2, []);
/* ---- level loading (ChangeLevel) ---- */
GVAR_FAR(u32, MapFlags, []);        /* map flags */
GVAR_FAR(u16, LevelLoadedFlag);
/* ---- frame (RunGameFrame) ---- */
GVAR_FAR(ProfTimer, RootCounterSamples, []);        /* frame profiler timers, see ProfSection */
GVAR_FAR(u32, SavedStackPointer);          /* the stack pointer saved while a section runs on the scratchpad stack */
GVAR_FAR(u16, ActiveObjectCount);
GVAR_FAR(u8, ProfileFrameIndex);
/* ---- main loop of the game (GameMainLoop) ---- */
GVAR_FAR(u8, SceneRecords, []);         /* 5 byte records per scene index: start values, byte 3 = file index */
GVAR_FAR(u8, SceneIndex);           /* scene index 0..11 */
GVAR_FAR(u16, VisitedEntryCount);
GVAR_FAR(u32, MainLoopVSyncMode);          /* VSync mode of the main loop */
GVAR_FAR(u32, RenderCommandStats, []);        /* word 0 of the render core: command counter */
GVAR_FAR(u8, GlobalByteTable, []);
GVAR_FAR(const u8, MoveActorSimpleName, []);
GVAR_FAR(void *, CurrentMoveOwner);
GVAR_FAR(s32, MoveStepX);
GVAR_FAR(s32, MoveStepY);
GVAR_FAR(s32, MoveStepZ); /* distance moved by MoveActorOfSlot */
GVAR_FAR(const u8, MoveActorName, []);
GVAR_FAR(const u8, MovePlayerActorName, []);
GVAR_FAR(const u8, MoveEnemyActorName, []);
GVAR_FAR(const u8, MovePlayerActorResetName, []);
GVAR_FAR(EventRecord, EventRecords, []);
GVAR_FAR(EventGroup, EventGroups, []);
GVAR_FAR(EvPos, EventPositions, []);
GVAR_FAR(u8, EventOrder, []);
GVAR_FAR(u8, EventShuffleFlags, []);
GVAR_FAR(u8, EventSubTypeMarks, []);
GVAR_FAR(u8, EventKind0Index);
GVAR_FAR(u8, EventOrderCursor);
GVAR_FAR(u8, EventKind2Index);
GVAR_FAR(u8, EventKind3Index);
GVAR_FAR(u8, FiredEventCount);
GVAR_FAR(u16, LastLoadedClueLevel);
GVAR_FAR(char, ClueSourceName, []);   /* source file name of the clue loader (assert strings) */
GVAR_FAR(char, ClueFileNameFormat, []);   /* sprintf format of the clue sub file name */
GVAR_FAR(HintRec, HintRecords, []);
GVAR_FAR(u8, PictureMapRect, []);
GVAR_FAR(s16, PictureTextX);
GVAR_FAR(s16, PictureTextY);
GVAR_FAR(s16, PanelSlidePhase);
GVAR_FAR(u32, StartPosX);
GVAR_FAR(u32, StartPosZ);
GVAR_FAR(const char, HintTriangleFormat, []);
GVAR_FAR(const char, HintCircleFormat, []);
GVAR_FAR(const char, HintSquareFormat, []);
GVAR_FAR(const char, HintCrossFormat, []);
GVAR_FAR(u8, EnemyAlertMode);
GVAR_FAR(u8, GraphMarkByte);
GVAR_FAR(u8, GraphCount);
GVAR_FAR(u8, EncounterCount);
GVAR_FAR(MapObj *, GraphList, [7]);
GVAR_FAR(const void *, EncounterTable, []);
GVAR_FAR(struct FileSlot *, EncounterSlot);
GVAR_FAR(void *, EncounterPointer);
GVAR_FAR(KindRec, MapObjectKindRecords, []);
GVAR_FAR(u32 *, SavedOrderingTable);       /* saved ordering table pointer while a quad picture is drawn */
GVAR_FAR(char, BatcompPictureSourceName, []);    /* source file name of the picture drawer (assert strings) */
/* ---- ovl2_cameras ---- */
GVAR_FAR(char, CameraSourceName, []);       /* file name for asserts of the camera code */
GVAR_FAR(PauseEnt, DebugMenuLines, [4]);
GVAR_FAR(s16, MenuLineY);          /* y of the line being drawn */
GVAR_FAR(s16, DebugMenuCounter);
GVAR_FAR(s16, DebugMenuCursor);
GVAR_FAR(s16, DebugPage);
GVAR_FAR(u8, DebugPageEnabled, []);         /* 0x11 enable flags of the menu pages */
GVAR_FAR(const char *, DebugMenuLabels, [50]);
GVAR_FAR(u16, LevelNumberTable, []);
GVAR_FAR(u16, DebugMenuFlag);
GVAR_FAR(u16, DebugMenuValue);
GVAR_FAR(u16, DebugEffectModeSaved);
GVAR_FAR(u32, DebugEffectModeCurrent);
GVAR_FAR(char *, NumberReaderCursor);        /* cursor of the number reader ReadNextDecimal */
GVAR(u8, CharClassTable, []);                  /* character class table, bit 4 = digit */
GVAR(u16, OptionsChangedBits);
GVAR_FAR(char, DebugLabelValueFormat, []);
GVAR_FAR(char, DebugLabelNoneFormat, []);
GVAR_FAR(char, DebugLabelAllFormat, []);
GVAR_FAR(char, DebugLabelPolysFormat, []);
GVAR_FAR(char, MenuCursorArrowText, []);
GVAR_FAR(char, StartPointFileName, []);
GVAR_FAR(char, MappedCamFormat, []);
GVAR_FAR(char, CamLineFormat, []);
GVAR_FAR(char, CamFreeText, []);
GVAR_FAR(char, CamFixedText, []);
GVAR_FAR(char, CamJumpToText, []);
GVAR_FAR(char, CamMoveToText, []);
GVAR_FAR(char, CamClueSuffix, []);
GVAR_FAR(char, CamUnknownText, []);
GVAR_FAR(char, CamUnknownText2, []);
GVAR_FAR(char, CamNameNone, []);
GVAR_FAR(char, CamNameFollowPlayer, []);
GVAR_FAR(char, CamNameOverShoulder, []);
GVAR_FAR(char, CamNameBehindVehicle, []);
GVAR_FAR(char, CamNameHelicam, []);
GVAR_FAR(char, CamNameFollowBike, []);
GVAR_FAR(char, CamNameFollowVehicle, []);
GVAR_FAR(char, CamNameJhjVehicle, []);
GVAR_FAR(char, CamNameFollowFar, []);
GVAR_FAR(char, CamNameFollowClose, []);
GVAR_FAR(char, CamNameFollowHigh, []);
GVAR_FAR(char, CamNameFollowEnemy, []);
GVAR_FAR(char, CamNameFollowPlayerNS, []);
GVAR_FAR(char, CamNameFollowPlayerEW, []);
GVAR_FAR(char, CamNameLookAtFeet, []);
GVAR_FAR(char, CamNameWatchSwitch, []);
GVAR_FAR(char, CamNameSwimming, []);
GVAR_FAR(char, CamNameFirstPerson, []);
GVAR_FAR(char, CamNameJhjFirst, []);
GVAR_FAR(char, CamNameCrawl, []);
GVAR_FAR(char, CamNameHold, []);
GVAR_FAR(char, CamNameSolid, []);
GVAR_FAR(char, CamNameLook, []);
GVAR_FAR(char, CamNameNode, []);
/* ---- ovl2_text_800A73C8: camera code ---- */
GVAR_FAR(void *, CurrentCameraBlock);        /* the current camera block */
GVAR_FAR(s32, RenderCameraPosition, []);        /* render camera position x, y, z */
GVAR_FAR(char, CameraDebugFormat, []);
GVAR_FAR(char, CameraTaskName, []);
GVAR_FAR(char, PlayerCameraInitialName, []);
GVAR_FAR(char, PlayerCameraSetTargetName, []);
GVAR_FAR(char, PlayerCameraFollowName, []);
GVAR_FAR(u16, RequestedCameraMode);          /* the camera mode that the game asked for (0x40 = automatic) */
GVAR_FAR(s32, ZeroVector, []);        /* zero vector */
GVAR_FAR(char, CreateLiftName, []);
GVAR_FAR(s32, PlatformSpeeds, []);        /* platform speeds */
GVAR_FAR(const u8, CumulativeChanceRows, []);   /* 7 byte rows of cumulative percentages */
GVAR_FAR(const s16, DirectionBaseAngles, []);  /* base angles of the direction codes */
GVAR_FAR(const s32, CellCodeTableA, []);
GVAR_FAR(const s32, CellCodeTableB, []);
GVAR_FAR(u32, SavedStartPositionX);
GVAR_FAR(u32, SavedStartPositionY);
GVAR_FAR(u32, SavedStartPositionZ);
GVAR_FAR(u16, SavedStartYaw);
GVAR_FAR(u16, ObjectFlickerRow);
GVAR_FAR(s32, PlayerDistance);
GVAR_FAR(s16, PlayerAngle);
GVAR_FAR(s16, PlayerAngleDifference);
GVAR_FAR(u8, PlayerAngleDirection);
GVAR_FAR(u8, ObjectYawDirection);
GVAR_FAR(u8, ActorYawDirection);
GVAR_FAR(const s16, VehicleRecordTable, []);
GVAR_FAR(u8, VehicleKindRecords, []);
GVAR_FAR(u8, CellDirectionCodes, []);
GVAR_FAR(char, CreateNewVehicleName, []);
GVAR_FAR(void *, CurrentVehicleMode);
GVAR_FAR(u16, MapCellFlagsWords, []);        /* cell table words at 0x80010000, this is the upper halfword of word 0 */
GVAR_FAR(u8, VehicleTargetTable, []);

GVAR_FAR(char, VehicleSourceName, []);        /* source file name of the vehicle code (assert strings) */
GVAR_FAR(u8, VcfgChunkName, []);
GVAR_FAR(const s16, RelativePlacementOffset, []);  /* 8 bytes: an offset vector (3 halfwords) for PlaceActorRelativeTo */
GVAR_FAR(u32, SteeringInputMask);          /* bit mask of the input directions seen by ApplySteeringFeedback */
GVAR_FAR(s16, CrashSceneTimer);
GVAR_FAR(u8, CornerPoints, []);         /* 4 records of 16 bytes: the corner points of the vehicle */
GVAR_FAR(s16, VehicleContactSide);
GVAR_FAR(Vec3, UpDirection);         /* a constant direction vector (up?) */
GVAR_FAR(VehicleSpawn, VehicleSpawnRows, []);

/* ---- ovl2_player: the player actor handler and the player slots ---- */
GVAR_FAR(struct FileSlot *, PlayerSlots, [8]);     /* player slots (0 = free) */
GVAR_FAR(void *, PlayerFilesBuffer);            /* buffer for the player files */
GVAR_FAR(u8, PlayerTexSetRecords5, []);
GVAR_FAR(u32, MarkedBitSet, []);            /* bit set */
GVAR_FAR(const u8, PlayerSourceName, []);
GVAR_FAR(const u8, SetPlayerStartPointName, []);
GVAR_FAR(u8, LastTickPhase);
GVAR_FAR(u8, LevelTickCounter);
GVAR_FAR(u8, LevelTickPhase);
GVAR_FAR(u8, EnergyTickCounter);
GVAR_FAR(u8, ClockSeconds);
GVAR_FAR(const u8, HitSoundKindMasks, []);
GVAR_FAR(u16, StickDpadBits);
GVAR_FAR(const u16, PadMaskIndexByKey, []);      /* pad button mask index by script key */
GVAR_FAR(ScriptFn, ScriptCommandHandlers, [49]);   /* handlers of the script command 0x500 */
GVAR_FAR(s32, StickMoveScaleX);
GVAR_FAR(s32, StickMoveScaleY);
GVAR_FAR(s16, PlayerTurnRate);
GVAR_FAR(u16, LastHeldButtons);
GVAR_FAR(u16, CameraModeTimer);
GVAR_FAR(s32, LedgeFallThreshold);
GVAR_FAR(s32, SpeedDecay);
GVAR_FAR(s32, TurnSpeedScale);
GVAR_FAR(s32, TurnSpeedStep);
GVAR_FAR(s32, TurnSpeed);
GVAR_FAR(s32, TurnLimit);
GVAR_FAR(s32, CameraPanStepX);
GVAR_FAR(s32, CameraPanStepY);
GVAR_FAR(s32, CameraClampXMax);
GVAR_FAR(s32, CameraClampXMin);
GVAR_FAR(s32, CameraClampYMax);
GVAR_FAR(s32, CameraClampYMin);
GVAR_FAR(s32, GravityStep);
GVAR_FAR(s32, JumpPower);
GVAR_FAR(s32, MaxFallSpeed);
GVAR_FAR(s32, MaxFlightFallSpeed);
GVAR_FAR(s32, JumpAnimSpeed);
GVAR_FAR(s32, LedgeStepLimit);
GVAR_FAR(u16, CameraPanOffsets, []);
GVAR_FAR(s16, ParticleSpawnDelay);
GVAR_FAR(u8, ParticleSequenceCounter);
GVAR_FAR(u8, PlayerHurtTimer);
GVAR_FAR(u16, DeathSequenceState);
GVAR_FAR(u16, DeathSequenceStarted);
GVAR_FAR(u16, DeathSequenceFlag);
GVAR_FAR(const s16, DefaultGadgetItems, []);
GVAR_FAR(const s16, DefaultWeaponItems, []);
GVAR_FAR(const s16, ExtraGadgetsBatman, []);
GVAR_FAR(const s16, ExtraWeaponBatman, []);
GVAR_FAR(const s16, ExtraGadgetsBatgirl, []);
GVAR_FAR(const s16, ExtraWeaponBatgirl, []);
GVAR_FAR(const s16, ExtraGadgetsRobin, []);
GVAR_FAR(const s16, ExtraWeaponRobin, []);
GVAR_FAR(ScriptRec, ComboScript0, [12]);
GVAR_FAR(ScriptRec, ComboScript1, [16]);
GVAR_FAR(ScriptRec, ComboScript2, [8]);
GVAR_FAR(ScriptRec, ComboScript4, [7]);
GVAR_FAR(ScriptRec, ComboScript5, [9]);
GVAR_FAR(const AnimStep *, LandAnimationList);
GVAR_FAR(ScriptRec, ComboScript3, [13]);
GVAR_FAR(ScriptRec, BatmanComboScript, [4]);
GVAR_FAR(ScriptRec, BatgirlComboScript, [4]);
GVAR_FAR(ScriptRec, RobinComboScript, [4]);
GVAR_FAR(const u8, CheckExitWaterName, []);
GVAR_FAR(const u8, CameraTargetParams, []);
GVAR_FAR(const void *, FocusActor);
GVAR_FAR(PadScript, PadPortInitTable, [30]);
GVAR_FAR(PadScript, BatmanPadScripts, [13]);
GVAR_FAR(PadScript, BatgirlPadScripts, [16]);
GVAR_FAR(PadScript, RobinPadScripts, [16]);
GVAR_FAR(u16, PlayerWord);
GVAR_FAR(u16, PlayerFlagWord);
GVAR_FAR(u16, ComboStepCounter);
GVAR_FAR(u16, ComboRepeatCounter);
GVAR_FAR(u8, ComboHistoryPosition);
GVAR_FAR(u16, ComboHistory, []);
GVAR_FAR(u16, ComboInput, []);
GVAR_FAR(AnimStep, ComboStepList, []);       /* the running combo as an animation list */
GVAR_FAR(const AnimStep *, ComboStepTables, [21]);
GVAR_FAR(ComboRec, BatmanComboMoves, [14]);
GVAR_FAR(ComboRec, BatgirlComboMoves, [14]);
GVAR_FAR(ComboRec, RobinComboMoves, [14]);
GVAR_FAR(s16, LastVerticalSpeed);
GVAR_FAR(const u8, PlayerInVehicleName, []);
GVAR_FAR(const u8, TeleportName, []);
GVAR_FAR(const u8, ForceDuctName, []);
/* ---- ovl2_enemies: enemies (list of scene objects, sorting, per kind tables) ---- */
GVAR_FAR(char, EnemySourceName, []);       /* source file name of the enemy code (assert strings) */
GVAR_FAR(u8 *, EnemyRecordTable);          /* table of 210 byte records (one per level / kind), halfwords at 0x8C */
GVAR_FAR(u16, DefaultEnemyValues, []);        /* default values of the halfwords at 0x8C of a EnemyRecordTable record */
GVAR_FAR(MapObj *, LastNumberedGraph);   /* the path graph whose numbering RebuildNodeNumbering built last */
GVAR_FAR(u16, GraphNeighbourOffsets, []);        /* four neighbour cell offsets */
GVAR_FAR(u16, EnemyRandomPart);
GVAR_FAR(void *, LevelDataBase);        /* level data base (enemy file goes 0x9800 behind it) */
GVAR_FAR(u16, WorldObjectCount);          /* number of world objects */
GVAR_FAR(u8, NmesChunkName, []);
GVAR_FAR(u8, IllegalDamageMoveFormat, []);
GVAR_FAR(u8, CreateEnemyFromChunkName, []);
GVAR_FAR(u8, EnemyHitPending);
GVAR_FAR(FlashRec, FlashRecords, []);
GVAR_FAR(AnimStep, ActorIdTable, [3]);
GVAR_FAR(struct FileSlot *, NearClipDistance);
GVAR_FAR(s32, HudRightPicture);
GVAR_FAR(s32, HudLeftPicture);
GVAR_FAR(s16, HudBlendValue);
GVAR_FAR(s16, MinimapCenterX);
GVAR_FAR(s16, MinimapCenterZ);
GVAR_FAR(s16, PanelSlideStep);
GVAR_FAR(s16, PanelSlidePhase);
GVAR_FAR(MapScrollCb, MinimapScrollCallback);

GVAR_FAR(Rect, HudQuadRect);
GVAR_FAR(u8, HudQuadColour, []);
GVAR_FAR(u8, MissionProgress);
GVAR_FAR(u8, WhiteRgb, []);
GVAR_FAR(u8 *, PrimitiveBufferCursor);
GVAR_FAR(u8 *, PrimitiveBufferEnd);
GVAR_FAR(u32, PrimitiveCount);
GVAR_FAR(u8, AreaVariant, []);
GVAR_FAR(u8, CurrentLevelNumber, []);
GVAR_FAR(u8, EffectModeBits, []);
GVAR_FAR(s16, HudPictureIndices, []);
GVAR_FAR(u8, HudMessageTimer);
GVAR_FAR(u8, HudMessageId);
GVAR_FAR(u8, HudMessageColoursSet1, []);
GVAR_FAR(u8, HudMessageColoursSet2, []);
GVAR_FAR(u8, HudDefaultColours, []);
GVAR_FAR(u8, HudMessageColoursSet4, []);
GVAR_FAR(u8 *, HudMessageColours);
GVAR_FAR(s16, HudBoxRows, []);
GVAR_FAR(u32 *, CurrentOrderingTable);
GVAR_FAR(s16, HudPictureOffsetTable, []);
GVAR_FAR(s8, HudOffsetTable, []);
GVAR_FAR(u8, ClockHours);
GVAR_FAR(u8, ClockMinutes);
GVAR_FAR(s16, HudPictureBlocks, []);
GVAR_FAR(const char, IntFormat, []);                 /* "%d" */
GVAR_FAR(u8, HudRgbA, []);
GVAR_FAR(u8, HudRgbB, []);
GVAR_FAR(s16, HudGadgetPictureTable, []);
GVAR_FAR(u8, HudGadgetColour, []);
GVAR_FAR(u16, HudGaugeValue);
GVAR_FAR(u16, HudBoxIds, []);
GVAR_FAR(s16, SharedBossHitPoints);
GVAR_FAR(s16, HudFramePictureTable, []);
GVAR_FAR(const char, MenuItemValueFormat, []);
GVAR_FAR(const char, MenuItemTextFormat, []);

/* ---- text_8009B620 part 2: HUD item lists ---- */
GVAR_FAR(s16, PanelTextIndices, []);                         /* 3 text indices per entry */
GVAR_FAR(Rect, PanelTitleRect);
GVAR_FAR(u8, PanelTitleColour, []);
GVAR_FAR(s16, PaneScrollStep);
GVAR_FAR(HudLine, GaugeColumnLines, []);
GVAR_FAR(u16, PaneScrollStepY);
GVAR_FAR(u32, LevelState);
/* ---- text_8009B620 part 3: pane callbacks ---- */
GVAR_FAR(s32, GadgetSavedState);
GVAR_FAR(s32, PauseSavedState);
GVAR_FAR(u16, BackdropLightPhases, [2]);
GVAR_FAR(s16, BackdropLightX);
GVAR_FAR(s16, BackdropLightY);
GVAR_FAR(struct Menu *, PreviousMenu);
GVAR(s16, SineTable, []);
GVAR_FAR(const char, HintUpDownCrossFormat, []);
GVAR_FAR(const char, HintUpDownLeftRightFormat, []);
GVAR_FAR(const char, HintLeftRightCrossTriangleFormat, []);
GVAR_FAR(GameCmdFn, ScriptHandlerTable, [130]);  /* handler per opcode 0x00..0x81 */
GVAR_FAR(char, DebugTextBuffer, []);       /* debug text buffer */
GVAR_FAR(const char, ScriptDebugFormat, []); /* "%d:%d (%d,%d,%d,%d)..." */
GVAR_FAR(u32, MarkedBitSet, []);
GVAR_FAR(u16, MissionLevelTableRound0, []);        /* 24 level entries of 4 bytes, low byte = level */
GVAR_FAR(u8 *, CurrentLevelRecord);          /* current level record, byte 0 = level */
/* ---- text_8009B620 part 5: pause / sound option menu (0x800A010C..0x800A0BC0) ---- */
GVAR_FAR(s32, SpinningModelScale, [3]);
GVAR_FAR(u16, SpinningModelId);
GVAR_FAR(s16, SpinningModelTimer);
GVAR_FAR(const char, PercentFormat, []);
GVAR_FAR(s16, SpinAngle0);
GVAR_FAR(s16, SpinAngle1);
GVAR_FAR(s16, SpinAngle2);
GVAR_FAR(u16, ClockTicks);
GVAR_FAR(u8, MissionsDone);
GVAR_FAR(u8, MissionStartFlag);
GVAR_FAR(u8, MissionLevelTableRound1, []);
GVAR_FAR(u8, MissionLevelTableRound2, []);
GVAR_FAR(u8, MissionTableBytes, []);

/* ---- text_8009B620 part 6: mission tables (0x800A3190..) ---- */
GVAR_FAR(u8, CurrentLevelProgress, []);
GVAR_FAR(u8, LevelProgressBytes, []);
GVAR_FAR(u8, LevelVisitCounts, []);
GVAR_FAR(u16, LevelStateBits, []);
GVAR_FAR(u32, RandomTimeStamp);
GVAR_FAR(u32, RandomTimeStampPrev);
GVAR_FAR(u32, NostalgiaHighScore);
GVAR_FAR(u16, RememberedBatcompId);
GVAR_FAR(s16, WipeBarHeight);
GVAR_FAR(s16, WipeBarPosition);
GVAR_FAR(u8, ProgressQuadColoursA, []);
GVAR_FAR(u8, ProgressQuadColoursB, []);
GVAR_FAR(u8, ProgressQuadColoursC, []);
GVAR_FAR(u8, ProgressQuadColoursD, []);
GVAR_FAR(const char, AlarmFlagsFormat, []);
GVAR_FAR(const char, AlarmFlagBText, []);
GVAR_FAR(const char, EmptyText, []);
GVAR_FAR(const char, AlarmFlagAText, []);
GVAR_FAR(const char, AlarmFlagDText, []);
GVAR_FAR(const char, AlarmText, []);
GVAR_FAR(const char, HereText, []);
GVAR_FAR(const char, AlarmDebugFormat, []);
GVAR_FAR(const char, CompleteText, []);
GVAR_FAR(const char, FailText, []);
GVAR_FAR(const char, WinText, []);
GVAR_FAR(u8, BackdropTileOffsets, []);
GVAR_FAR(u8, BackdropTileNumbers, []);
GVAR_FAR(u8, HudBarBackColour, []);
GVAR_FAR(u8, HudBarFlashColour, []);
GVAR_FAR(u8, HudBarBackColourAlt, []);
GVAR_FAR(u8, HudBarFillColourAlt, []);
GVAR_FAR(u8, HudBlinkColour, []);
GVAR_FAR(u8, HudTileColour, []);
GVAR_FAR(s16, HudTileOffsetTable, []);
GVAR_FAR(u16, HudTileX);
GVAR_FAR(u16, HudTileY);
GVAR_FAR(u8, HudLastValueA);
GVAR_FAR(u8, HudBlinkTimerA);
GVAR_FAR(u8, HudLastValueB);
GVAR_FAR(u8, HudBlinkTimerB);
GVAR_FAR(u8, HudBarSpecialColour, []);
GVAR_FAR(u8, HudBarFillColour, []);
GVAR_FAR(FlashRec, HudBarFlashRec);
GVAR_FAR(FileSlot *, HelperObject);
GVAR_FAR(u32, ObjectKindSounds, []);
GVAR_FAR(s16, ObjectKindStartTable, []);
GVAR_FAR(const u8, SendBatCarToPlayerName, []);
GVAR_FAR(const char *, CapeColourTables, [6]);
GVAR_FAR(u8, DefaultTriggerEntry, []);
GVAR_FAR(u8, GlobalLightRecords, []);
GVAR_FAR(u8, LightColourTable, []);
GVAR_FAR(u8, BlendedLightColours, []);
GVAR_FAR(u8, LastBlendColour, []);
GVAR_FAR(u8, LightSlotAEnabled);
GVAR_FAR(u8, LightSlotAAlt);
GVAR_FAR(u8, LightSlotBEnabled);
GVAR_FAR(u8, LightSlotBAlt);
GVAR_FAR(u16, LastBlendAmount);
GVAR_FAR(u32, LightFlashCursor);
GVAR_FAR(u8, LightFlashTable, []);
GVAR_FAR(u8, LightFlashSaved, []);
GVAR_FAR(FileSlotFn, PickupStateFunctions, [4]);
GVAR_FAR(const u8, CreatePickupName, []);
GVAR_FAR(const u8, AddPowerPickupName, []);
GVAR_FAR(const u8, SubPowerPickupName, []);
GVAR_FAR(const u8, SetPowerPickupName, []);
GVAR_FAR(const u8, GiveWorldPosnName, []);
GVAR_FAR(const u8, GiveWorldPositionName, []);
GVAR_FAR(const u8, WaitTillPickupName, []);
GVAR_FAR(const u8, KillIfName, []);
GVAR_FAR(s32, MoveStepX);
GVAR_FAR(s32, MoveStepY);
GVAR_FAR(s32, MoveStepZ);
GVAR_FAR(u16, ParticleAngleCounter);
GVAR_FAR(u16, EffectCounter);
GVAR_FAR(const void *, FocusActor);
GVAR_FAR(u8, ParticleColourR);
GVAR_FAR(u8, ParticleColourG);
GVAR_FAR(u8, ParticleColourB);
GVAR_FAR(u8, ParticleBaseColourR);
GVAR_FAR(u8, ParticleBaseColourG);
GVAR_FAR(u8, ParticleBaseColourB);
GVAR_FAR(u32, ThrowSoundTick);
GVAR_FAR(s16, GuidedHeading);
GVAR_FAR(u8, BeamTickCounter);
GVAR_FAR(u8, BeamStepCounter);
GVAR_FAR(u16, WindPhase);
GVAR_FAR(s16, EnemyCounter);
GVAR_FAR(u8, EnemyHudPictureTable, []);
GVAR_FAR(u16, BossCounter);
GVAR_FAR(s16, BossValue);
GVAR_FAR(u8 *, BossObject);
GVAR_FAR(const u8, BossParticleColours, [4]);
GVAR_FAR(u16, HitReactionTable, []);
GVAR_FAR(Particle, ParticlePool, [127]);
GVAR_FAR(struct Particle *, ParticleFreeList);
GVAR_FAR(u32, ParticleActiveCount);
GVAR_FAR(u8, ViewMatrix, []);
GVAR_FAR(EmitterDesc, EmitterDescriptors, []);
/* indexed with the emitter id, 0x40 .. 0x55 */
GVAR_FAR(SmokeDesc, SmokeEmitterDescriptors, [22]);
GVAR_FAR(s16, FlarePhaseTable, []);
GVAR_FAR(s16, FlareRingIndexTable, []);
GVAR_FAR(u8, ScreenQuadTableA, []);
GVAR_FAR(u8, ScreenQuadTableC, []);
GVAR_FAR(u8, ScreenQuadTableB, []);
GVAR_FAR(u8, ScreenQuadTableD, []);
GVAR_FAR(void *, TrailBuffer);
GVAR_FAR(s16, TrailStart);
GVAR_FAR(s16, TrailTail);
GVAR_FAR(u32, TrailColour);
typedef u32 (*EnemyStateFn)(u8 *);
GVAR_FAR(EnemyStateFn, EnemyBehaviourFunctions, [61]);
GVAR_FAR(const u8, EnemyTask1Name, []);

void FreeDisplayBuffers(void);
void FreeAllPooledSlots(void);
void NormalizeAndClampVector(Vec3 *v);
void RegisterActorInCell(Actor *a);
/* GetMessageOffset ignores its 2nd / 3rd argument, but this overlay passes them (same function, 3 argument prototype). */
int MsgOffset3(const TileRec *msg, int x, int z) PLAT_LABEL("GetMessageOffset");
struct ModelEntry *GetModelEntry(int id);
int AllocVramRegionMode3(void *entry, int w, int h);
void LoadAllTextureSlots(void);
void ShutdownSoundSystem(void);
void UpdateSound(void);
void AllocModelLists(void);
void ReleaseSoundChannels(void *cmd);
void EndLevelMap(u32 level);
FileSlot *StartExtraMapLoad(void);
void SelectActors(u16 which);
void SetVehicleMode(void *a);
void FreeLevelSfxBank(void);
void LoadFixedTextureSlots(u16 a);
void ClearScreenFxCallback(void);
void PlaySoundFlat(u32 a);
void InitPadPort(int a);
int CreateVramSlotTable(u32 size);
void ClearMapBuffers(void);
void ResetMessageUsage(void);
void FreeHelperObject(void);
void SetEffectMode(int a);
void StoreStartPos(u32 a, u32 b, int c);
void SetLoadingProgress(int step);            /* progress marker of the load screen */
void ResetMapContexts(u32 level);
void LoadLevelSoundConfig(int id);
void ReleaseAllMapObjects(void);
void EmptyActorFunc(u32 level);
void UpdateMapFileSlots(u32 level);
void SetCurrentCameraBlock(void *a);
void SetupViewAngleTable(u32 level);
void FinishLoadingScreen(void);
/* The callee ignores or takes more arguments than its (older) prototype says; same functions, wider prototypes. */
void LoadScreenHandler3(u32 flags, u32 id, u32 level) PLAT_LABEL("LoadScreenHandler");
void MAP_LevelDataBND_Setup32(u32 level) PLAT_LABEL("LoadLevelDataFile");
void CMAP_func1(u32 level) PLAT_LABEL("LoadCmapFile");
void TextureHandler1(u32 level) PLAT_LABEL("TextureHandler");
void DrawMessageBox(int flag);
void SetupMapView(s16 sel);
u32 PollControllers(u32 mask, u32 wait);
void WaitForControllers(u32 mask);
void KeepMaxTimeCounters(void);
int ReturnZeroStub3(AssetEntry *e, void *buf, u32 size) PLAT_LABEL("ReturnZeroStub");
u32 SetCurrentFontWindowIfAllowed(u32 a);
void UpdateScreenTransition(void);
void StartPadReplay(s16 idx, void *buf, u32 size);
void StartPadRecording(s16 idx, void *buf, u32 size);
void EndPadRecording(s16 idx);
void EndPadReplay(s16 idx);
void *FindObjectInBox(void *pos, void *list, int a, u32 b);
void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out);
u32 LookupActorCell(void *unused, Actor *a, const void *unused2);
int GetGroundDistanceShifted_1(const Vec3 *pos) PLAT_LABEL("GetGroundDistanceShifted");
int GetGroundDistance(const Vec3 *a, const Vec3 *b, Vec3 *out);
void ApplyHit(Fsm *target, Fsm *src, int a, int b);
FileSlot *FindObjectNearPoint(Actor *a, void *list, Vec3 *q);
u32 IsEnemyDeadOrMissing(Fsm *s);
void GetObjectVisibility_NoArg(void) PLAT_LABEL("GetObjectVisibility");
void FreeModelLists(void);
u16 MapEventIdToIndex(u32 id);
u16 LookupLevelPair(u32 a, u16 *x, u16 *y);
void CopyBytes(void *dst, const void *src, u32 n);
EventRecord *GetEventRecord(u16 id);
EventGroup *GetEventGroup(u16 id);
void GetEventMapPosition(u16 id, s16 *x, s16 *y);
u16 GetEventPositionHalfword(u16 id);
u16 CanStartEvent(u16 id);
u16 IsEventReadyToArm(u16 id);
u16 ArmEvent(u16 id);
u16 PickBestMatchingGroup(const u16 *arr, u16 *out);
void ResetKind6Event1B(void);
void SaveEventState(u8 *dst);
void DrawModelAsPicture(int a, int b, int c, int d);
void SetFontWindowColour(u32 index, u8 r, u8 g, u8 b);
void SetCurrentLevelId(int a);
void DrawHintRecord(u16 id);
int GetCursorStep(int a, u32 b);
void SetupEncounter(Actor *a);
void SetMusicVolume(u16 volume);
void SetChannelVolumeScale(u16 volume);
void SelectPadLayout(u16 a);
void SetColourScale(u8 v);
u8 GetColourScale(void);
void SetDebugLineIndex(int a);
void SendConsoleLinesToHook(u32 count);
void PrintVramMapCompact(void);
void SaveSoundVideoSettings(u8 *slot);
void RotateVectorByAnglesAdd(const void *rot, const void *in, const void *pos, void *out);
void SetupCameraFromActorAndJump(CameraBlock *c, Actor *src, const u16 *rot, const void *m);
s16 GetDirectionAngleXZ(const void *a, const void *b);
int ApproxDistanceXZ(const void *a, const void *b);
int GetDistanceXZ(const void *a, const void *b);
void ClearSoundSlot(u8 *p);
void PlaySoundAtSource(const s32 *pos, int a, u8 *b, int c);
void StopSourceSoundInSlot(const s32 *pos, int a, u8 *b);
void ResetCameraModes(CameraBlock *c);
s16 GetCameraYawSpeed(void);
int GetBlockFloorHeight(const TileRec *rec, int x, int z);
int GetBlockCeilingHeight(const TileRec *rec, int x, int z);
u32 GetObjectVisibility(void *obj) PLAT_LABEL("GetObjectVisibility");
u8 AngleToDirectionNumber(int a);
int ApproxDistance2D(int dx, int dz);
void StopAllSourceSounds(void *p);
void CreatePlatforms(MapObj *L);
void StoreStartPositionToSave(SaveSlot *a);
u8 GetStartVariant(void);
void RegisterActorInCell2(Actor *a, int b) PLAT_LABEL("RegisterActorInCell");
int GetGroundDistanceShifted(const Vec3 *a, const Vec3 *b) PLAT_LABEL("GetGroundDistanceShifted");
s16 StartObjectLoopSound(void *obj, int kind);
void PlayEffectSound3B(const void *pos);
void PlayEffectSound3A(const void *pos);
void PlayEffectSound3C(const void *pos);
void UpdateObjectLoopSound(void *obj);
s32 NormalizeVectorExact(Vec3 *v);
void BreakModelIntoDebris(void *a, void *b);
FileSlot *CreateEffectEmitter(void *a, int b);
s16 GetAngleDifference(int a, int b);
int catan(int v);
u8 LookupDirectionByte(u32 index);
FileSlot *SpawnProjectile(Vehicle *v, Actor *a, s32 *pos, int type);
void AllocSfxSpuMemory(u32 size);
MocapObj *ReleaseFirstActiveActor(void);
void ResetActor(MocapObj *a);
void PlaySoundWithPitchSpread(const s32 *p, int b, int c, int d);
void StopSourceSound(const s32 *p, int b);
void ResetActorsAndRecords(void);
FileSlot *SpawnProjectileForActor(Actor *b, Actor *a, void *pos, int kind) PLAT_LABEL("SpawnProjectile");
int StartActorAnimation(MocapObj *a, u32 id);
int StartActorAnimationAtSpeed(MocapObj *a, u32 id, u32 speed);
int SetActorAnimationMovement(MocapObj *a, u32 id, u32 speed);
void PlayRandomSoundFromTable(const void *pos);
void CountDownSpecialCharge(ActorDef *def);
void EmptyActorFunc2(void);
void PlayerJumpStart(Actor *a, Actor *b);
void ClearMusicState(void);
u32 GetEffectMode(void);
void EndMuzzleFlash(void *obj);
void UpdateParticleChain(void *list, u32 (*fn)(Particle *));
FileSlot *CreateMuzzleFlash(void *obj, int a);
void SetCameraTargetActor3(Actor *a, s16 *b, const void *c) PLAT_LABEL("SetCameraTargetActor");
void StartActorMovement(MocapObj *a);
int StepActorAnimation(MocapObj *a);
int StartActorAnimationList(MocapObj *a, const AnimStep *list);
void SplitActorPositionAccumulators(MocapObj *a, s16 *out);
void RunPlayerCommandQueue(Fsm *f, Actor *a, Actor *b);
void SaveActorKindRecords(u8 *base);
u32 GetPlayerWord(void);
void LowerComboStep(void);
void SetObjectField14(MocapObj *a, const AnimStep *tab);
void ChangeSpawnKindWithFade(int type);
int GetDirectionAngleXZ2(const void *a, const void *b) PLAT_LABEL("GetDirectionAngleXZ");
void *GetVehicleModeOf(void *obj) PLAT_LABEL("GetVehicleMode");
u32 GetEnemyRecordValue(void *obj);
int StartObjectScript(void *obj, void *p, u32 c);
u16 IsInMissionProgressWindow(u32 a, u32 len);
u8 GetMissionTableByte(void);
u16 GetCurrentLevelId(void);
int GetVectorAngle(int x, int y);
void SetDefaultScreenOffset(void);
void SetScreenOffset(int x, int y);
void SelectNextListEntry(MenuItem *it, Menu *pane);
void SelectPreviousListEntry(MenuItem *it, Menu *pane);
void PlayEffectSound14(void);
void DisableStickAsDpad(void);
void ClearMenuStack(void);
void ToggleMenuFlag(void);
void PopMenu(int a, int b);
void ResumeSound(void);
void RunCurrentMenuInput(void);
void DrawCentredText(int x, char *s);
void SuspendLevelAudio(void);
void ResumeLevelAudio(void);
void StartPieceAnimationLoops(MapObj *piece);
void StartPieceScripts(void *piece);
void PauseSound(void);
void UpdateLevelState(void);
void CopyBuffer(void *local, void *buf, int size, u32 mode);
void LoadGameProgress(void *buf);
void SaveGameProgress(u8 *buf);
void QueueGouraudQuadColours3(const void *r, const void *rgb, int unused) PLAT_LABEL("QueueGouraudQuadColours");
/* ---- text_800B2F4C: object helpers, path finding, cheats ---- */
s16 GetSVectorDistance(const s16 *a, const s16 *b, s16 *diff);
void StartMusic(u32 a, void *b);
void ReplaceHelperObject(Actor *a);
void FreeHelperObject(void);
void UpdateHelperObject(void);
u32 GetObjectFacingAngle(CapeObj *o);
void UpdatePieceLights(MapObj *piece);
u8 *BlendGlobalLights(u8 *col, u32 t);
int ApproxDistance3D(const s32 *a, const s32 *b);
void SpawnPiecePickups(u8 *piece);
int ApplyAreaDamage(FileSlot *vs, u8 *vo, int radius, u32 dmg, int z);
u32 TryIncrementEffectCounter(void);
void PlayEffectSound13(u8 *p, int a);
void InitWorldAfterLoad(MapObj *world);
void ResetAndActivateActor(MocapObj *p);
int GetNChunkValue(const MocapObj *m);
u32 GetDistance3D(const s32 *pos, const s32 *p, s32 *out);
void PlayRandomSoundOfThree(u8 *p);
void GetScrollDelta(MocapObj *a, s16 *out);
void RunActorCommandQueue(const void *unused, void *obj_, Actor *pos);

/* ---- menus: input tables, items and menu records (imported into native objects) ---- */
GVAR_FAR(MenuInput, GadgetListInputs, [32]);
GVAR_FAR(MenuItem, SecondListItems, [12]);
GVAR_FAR(Menu, SecondListMenu);
GVAR_FAR(MenuItem, FirstListItems, [16]);
GVAR_FAR(Menu, FirstListMenu);
GVAR_FAR(MenuInput, ThirdMenuInputs, [6]);
GVAR_FAR(MenuItem, ThirdMenuItems, [1]);
GVAR_FAR(Menu, ThirdMenu);
GVAR_FAR(MenuInput, PauseMenuInputs, [32]);
GVAR_FAR(MenuItem, PauseMenuItems, [6]);
GVAR_FAR(Menu, MainPauseMenu);
GVAR_FAR(MenuInput, SoundMenuInputs, [6]);
GVAR_FAR(MenuItem, SoundMenuItems, [1]);
GVAR_FAR(Menu, SoundSubMenu);
GVAR_FAR(MenuInput, CursorMenuInputs, [10]);
GVAR_FAR(MenuItem, CursorMenuItems, [1]);
GVAR_FAR(Menu, CursorMenu);
#define GadgetMenuFlags (PauseMenuItems[2].flags)
#define PanelSlideRange (*(s16 *)&MainPauseMenu.cursor)
#define SoundMenuCursor (SoundMenuItems[0].arg)
#define SoundMenuMode (SoundSubMenu.pageMode)

#ifdef BAT_ORIGINAL_LAYOUT
GVAR_FAR(void **, Overlay5FunctionTable);   /* function table of a loaded overlay (overlay_tables.h) */
#endif

#endif
