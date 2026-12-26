#ifndef TOWN_MAP_BODY_H
#define TOWN_MAP_BODY_H

#include "common.h"
#include "engine/window/params.h"

/* Town map control bodies created by town_map_set (pool flags 0x11).
 * The node header supplies the separate position and sprite pointers. */

struct TownMapBody;
struct ObjectPosition;
struct SpriteFrameState;
/* An update of a map control. Its callers pass the body, the position and the sprite; some routines take the body alone. */
typedef void (*TownMapUpdate)();

typedef struct TownMapBody {
    /* 0x00 */ WindowModel *context;
    /* 0x04 */ s32 image; /* cleared only: the window records hold an image here */
    /* 0x08 */ void (*window_callback)(DRAW_DESC *);
    /* copy_window_params fills both layers of the window draw descriptor. */
    /* 0x0C */ TEX_RECT textured;
    /* 0x28 */ TEX_RECT solid;
    /* 0x44 */ u8 pad_44[0x1C];
    /* 0x60 */ u16 unk_60;
    /* 0x62 */ u8 pad_62[2];
    /* 0x64 */ s16 timer;
    /* 0x66 */ s16 type_id;
    /* 0x68 */ TownMapUpdate update;
    /* 0x6C */ TownMapUpdate next_update;
    /* 0x70 */ u8 pad_70[4];
    /* 0x74 */ s32 selection;
    /* 0x78 */ s32 entry_count;
    /* 0x7C */ u8 *entries;
    /* 0x80 */ u8 pad_80[0x54];
} TownMapBody;

void release_town_map_record(TownMapBody *body);

#endif
