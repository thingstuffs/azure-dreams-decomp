#ifndef INCLUDE_TOWN_SCENE_ENTRY_FLAG_QUERIES_H
#define INCLUDE_TOWN_SCENE_ENTRY_FLAG_QUERIES_H

#include "common.h"

struct TownObjectSet;

struct FlagTestRecord;
struct ScriptContext;
struct ScriptEntry8;

s32 set_entry_flag_if_viv_theater_ok(struct TownObjectSet *target, s32 value);
s32 set_sbs24_pad04_if_ready(void);
s32 set_taiin_if_ready(void);

extern u16 D_00003F5A[];
extern s16 D_80018740[];
extern u8 D_80018748[];
extern s8 *D_80018880[];
extern s16 D_8001888C[];
extern u8 D_80018CC0[9];
extern u8 D_80018D9F[9];
extern u8 D_80018E42[9];
extern u8 D_8001A212[];
extern u8 D_8001BDB4[16];
extern char D_8001BF7C[];
extern char bar_casino_build_response_text[];
extern u8 D_8001E20F[16];
extern char D_80021EE4[];
extern char D_80022694[];
extern u8 D_00000DC4[];
extern u8 D_00000F48[];
extern u8 D_8001897D[];
extern s32 D_8001BB6C;
extern u8 D_8001E259[];
extern u8 D_8001E405[];
extern u8 town_map_selfi_kenka_override_response[];
extern u8 D_80700714[];
extern s32 pool_map_change_destination[];
#endif
