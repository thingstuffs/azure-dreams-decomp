#ifndef SHARED_TOWN_SERVICES_H
#define SHARED_TOWN_SERVICES_H
#include "shared/game_state.h"

/* Indirect-call table reached through the town root at +0x20. Observed extent: through the word at +0x350;
 * total allocation size unknown. callback_XXX names state only the demonstrated calling role and byte offset.
 * A member with a parameter list takes what every call through it passes: integers as int (the routine behind
 * the entry may take fewer or narrower ones) and pointers as passed. A member returns what the routine behind
 * its entry returns, and int where that routine is unknown, at +0x238, +0x2F8, +0x330 and +0x334 (a call
 * reads the result, or a local of type int (*)() holds the member) and at +0x230. An empty parameter list
 * remains where the calls through a member pass different argument counts or different kinds of value at one
 * position. +0x74 returns a record pointer. Per-use casts may retain stricter prototypes or a noreturn
 * attribute where the caller needs it. */
/* Town-scene engine service table reached through the scene root at +0x20.
 * Scene and event callbacks borrow these slots; the table initializer remains untraced. Slot offset / 4 is
 * the entry of the town script call table at 0x800D3CC8 (+0x280 play_sound is entry 160, SD_Call), so a
 * slot named after a developer symbol is that table entry (+0x04C entry 19, +0x228 entry 138). */
struct DungeonItemEntry;
struct InputRecord;
struct MotionSource;
struct ObjectNodeHeader;

typedef void (*TownChangeMapCallback)(struct InputRecord *input);

typedef struct TownServiceTable {
    /* 0x000 */ unsigned char pad_000[0x3C];
    /* 0x03C */ s32 (*town_map_set)(void *, s32); /* entry 15, S_town_map_set */
    /* 0x040 */ unsigned char pad_040[0x4];
    /* 0x044 */ int (*callback_044)(int); /* town_map_del */
    /* 0x048 */ s32 (*CheckBuildBuildingLandNo)(s32, void *); /* entry 18, S_CheckBuildBuildingLandNo */
    /* 0x04C */ void (*BuildLandBuilding)(int, int);
    /* 0x050 */ int (*get_item_buy_money)();
    /* 0x054 */ int (*rand_sn)(int limit);
    /* 0x058 */ unsigned char pad_058[0x10];
    /* 0x068 */ struct ObjectNodeHeader *(*open_shop)();
    /* 0x06C */ int (*callback_06C)(struct DungeonItemEntry *); /* get_item_sell_money */
    /* 0x070 */ int (*callback_070)(int); /* CheckBuildBuildingLand */
    /* 0x074 */ void *(*callback_074)(int); /* plt_carry_on_chk_ext */
    /* 0x078 */ void (*callback_078)(int); /* plt_carry_item_del_ext */
    /* 0x07C */ void (*copy_monster_to_slot)(int, struct DungeonItemEntry *, TownSlotSnapshot *, signed char);
    /* 0x080 */ void (*load_name_window)(int);
    /* 0x084 */ void (*callback_084)(int); /* set_no_change_seq */
    /* 0x088 */ void (*callback_088)(int); /* mascot_anime_chg */
    /* 0x08C */ unsigned char pad_08C[0xDC];
    /* 0x168 */ int (*callback_168)(); /* diagnostic/count-report service; scene builders pass their resulting record counts */
    /* 0x16C */ unsigned char pad_16C[0x8];
    /* 0x174 */ int (*callback_174)(int);
    /* 0x178 */ unsigned char pad_178[0x18];
    /* 0x190 */ int (*callback_190)(int);
    /* 0x194 */ unsigned char pad_194[0x54];
    /* 0x1E8 */ void (*callback_1E8)(int); /* reserve_twch_load */
    /* 0x1EC */ void (*callback_1EC)(void); /* start_keima_func */
    /* 0x1F0 */ void (*callback_1F0)(void *); /* start_keima2_func */
    /* 0x1F4 */ void (*callback_1F4)(int); /* reserve_tw_mon_load(s32) */
    /* 0x1F8 */ unsigned char pad_1F8[0x10];
    /* 0x208 */ void (*callback_208)(int); /* tcame_chase_set */
    /* 0x20C */ int (*callback_20C)(int); /* both chase reset paths pass zero */
    /* 0x210 */ unsigned char pad_210[4];
    /* 0x214 */ int (*callback_214)(int); /* called before callback_20C in reset_town_camera_chase */
    /* 0x218 */ TownChangeMapCallback change_map;
    /* 0x21C */ int (*callback_21C)();
    /* 0x220 */ void *(*set_item_w0)(signed char, signed char, signed char, signed char);
    /* 0x224 */ int (*callback_224)();
    /* 0x228 */ int (*tcame_chase_fix_reset)();
    /* 0x22C */ unsigned char pad_22C[4];
    /* 0x230 */ int (*callback_230)(int); /* set_user_name_win */
    /* 0x234 */ unsigned char pad_234[0x4];
    /* 0x238 */ int (*callback_238)(int, int); /* tw_sd_sq_ld_call */
    /* 0x23C */ unsigned char pad_23C[0x8];
    /* 0x244 */ void (*callback_244)(int); /* player_now_ang_get */
    /* 0x248 */ int (*callback_248)();
    /* 0x24C */ unsigned char pad_24C[8];
    /* 0x254 */ void (*anyone_now_ang_get)(int);
    /* 0x258 */ void (*callback_258)(int); /* anyone_now_pos_get */
    /* 0x25C */ unsigned char pad_25C[0x8];
    /* 0x264 */ void (*callback_264)(int, int, int, int); /* mia_storker_set */
    /* 0x268 */ int (*callback_268)(int *, int); /* called with the address of the scene handler request word and 1; result unused */
    /* 0x26C */ int (*callback_26C)(unsigned char *, char *);
    /* 0x270 */ int (*callback_270)(struct MotionSource *); /* event_tori_in */
    /* 0x274 */ unsigned char pad_274[0x4];
    /* 0x278 */ void (*fukidasi_set)(int, int, int, int);
    /* 0x27C */ void (*callback_27C)(int); /* pool_clut_store */
    /* 0x280 */ short (*play_sound)(int);
    /* 0x284 */ unsigned char pad_284[0x8];
    /* 0x28C */ void (*callback_28C)(int); /* p_came_set */
    /* 0x290 */ void (*callback_290)(int); /* p_came_rotset */
    /* 0x294 */ unsigned char pad_294[0x10];
    /* 0x2A4 */ int (*town_movie3_call)(int); /* entry 169, FNO_town_movie3_call; the scene caller passes 0 */
    /* 0x2A8 */ unsigned char pad_2A8[0x18];
    /* 0x2C0 */ void (*callback_2C0)(void); /* start_gym_func */
    /* 0x2C4 */ struct ObjectNodeHeader *(*psn_lookable_get)(short);
    /* 0x2C8 */ int (*callback_2C8)(int); /* called with zero on slot setup */
    /* 0x2CC */ int (*callback_2CC)(int);
    /* 0x2D0 */ int (*callback_2D0)();
    /* 0x2D4 */ int (*callback_2D4)();
    /* 0x2D8 */ void (*came_bright_set)(unsigned int);
    /* 0x2DC */ int (*callback_2DC)(int);
    /* 0x2E0 */ int (*equip_item)(int, int);
    /* 0x2E4 */ void (*set_packed_flag)(int, int);
    /* 0x2E8 */ unsigned char pad_2E8[4];
    /* 0x2EC */ void (*callback_2EC)(int, int); /* town_rain_in */
    /* 0x2F0 */ unsigned char pad_2F0[4];
    /* 0x2F4 */ void (*callback_2F4)(int, int); /* town_se_reserve */
    /* 0x2F8 */ int (*callback_2F8)(int, int); /* town_seq_reserve; event service receiving the selected pair of signed town-event arguments */
    /* 0x2FC */ unsigned char *(*callback_2FC)(int); /* returns the message read by select_text_by_current_message */
    /* 0x300 */ int (*callback_300)(int);
    /* 0x304 */ void (*callback_304)(int, int); /* receives a matched entry's value id and its selected value */
    /* 0x308 */ unsigned char pad_308[4];
    /* 0x30C */ int (*callback_30C)(int); /* town_sd_sq_callagain_sub */
    /* 0x310 */ int (*callback_310)(int, int, int); /* tw_sd_sq_ld_call_sub */
    /* 0x314 */ s16 *(*callback_314)(int, int); /* returns a halfword the home event selection stores 0x25 through */
    /* 0x318 */ unsigned char pad_318[0x18];
    /* 0x330 */ int (*callback_330)(int); /* akichi_vivian_chk */
    /* 0x334 */ int (*callback_334)(int); /* event_fountain_chk */
    /* 0x338 */ unsigned char pad_338[8];
    /* 0x340 */ void (*callback_340)(int); /* town_sd_se_load_init */
    /* 0x344 */ int (*callback_344)();
    /* 0x348 */ unsigned char pad_348[8];
    /* 0x350 */ int (*callback_350)(int, int); /* event opcode dispatch tests its result before setting flags */
} TownServiceTable;

#endif
