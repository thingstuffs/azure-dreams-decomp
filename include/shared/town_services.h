#ifndef SHARED_TOWN_SERVICES_H
#define SHARED_TOWN_SERVICES_H
#include "shared/game_state.h"

/* Indirect-call table reached through the town root at +0x20.
 * Observed extent: through the word at +0x344; total allocation size unknown.
 * callback_XXX names state only the demonstrated calling role and byte offset.
 * Empty parameter lists preserve the incomplete prototype evidence. Most return
 * values are unused; int preserves the existing M2C_UNK word-return convention.
 * +0x74 returns a record pointer. Per-use casts may retain stricter prototypes
 * or a noreturn attribute where the caller needs it. See phase-12 DESIGN.md. */
/* Town-scene engine service table reached through the scene root at +0x20.
 * Scene and event callbacks borrow these slots; the table initializer remains untraced. Slot offset / 4 is
 * the entry of the town script call table at 0x800D3CC8 (+0x280 play_sound is entry 160, SD_Call), so a
 * slot named after a developer symbol is that table entry (+0x04C entry 19, +0x228 entry 138). */
struct DungeonItemEntry;
struct InputRecord;
struct Node;
struct TownListEntry;

typedef void (*TownChangeMapCallback)(struct InputRecord *input);

typedef struct TownServiceTable {
    /* 0x000 */ unsigned char pad_000[0x44];
    /* 0x044 */ int (*callback_044)();
    /* 0x048 */ unsigned char pad_048[0x4];
    /* 0x04C */ int (*BuildLandBuilding)();
    /* 0x050 */ int (*get_item_buy_money)();
    /* 0x054 */ int (*rand_sn)(int limit);
    /* 0x058 */ unsigned char pad_058[0x10];
    /* 0x068 */ int (*open_shop)();
    /* 0x06C */ int (*callback_06C)(struct DungeonItemEntry *); /* get_item_sell_money */
    /* 0x070 */ int (*callback_070)();
    /* 0x074 */ void *(*callback_074)();
    /* 0x078 */ int (*callback_078)();
    /* 0x07C */ void (*copy_monster_to_slot)(int, struct TownListEntry *, TownSlotSnapshot *, signed char);
    /* 0x080 */ void (*load_name_window)(int);
    /* 0x084 */ int (*callback_084)();
    /* 0x088 */ int (*callback_088)();
    /* 0x08C */ unsigned char pad_08C[0xDC];
    /* 0x168 */ int (*callback_168)(); /* diagnostic/count-report service; scene builders pass their resulting record counts */
    /* 0x16C */ unsigned char pad_16C[0x8];
    /* 0x174 */ int (*callback_174)(); /* lookup-failure service, called with 1 after a missing-entry diagnostic */
    /* 0x178 */ unsigned char pad_178[0x18];
    /* 0x190 */ int (*callback_190)();
    /* 0x194 */ unsigned char pad_194[0x54];
    /* 0x1E8 */ int (*callback_1E8)();
    /* 0x1EC */ void (*callback_1EC)(void); /* start_keima_func */
    /* 0x1F0 */ int (*callback_1F0)();
    /* 0x1F4 */ void (*callback_1F4)(int); /* reserve_tw_mon_load(s32) */
    /* 0x1F8 */ unsigned char pad_1F8[0x10];
    /* 0x208 */ int (*callback_208)();
    /* 0x20C */ unsigned char pad_20C[0xC];
    /* 0x218 */ TownChangeMapCallback change_map;
    /* 0x21C */ int (*callback_21C)();
    /* 0x220 */ void *(*set_item_w0)(signed char, signed char, signed char, signed char);
    /* 0x224 */ int (*callback_224)();
    /* 0x228 */ int (*tcame_chase_fix_reset)();
    /* 0x22C */ unsigned char pad_22C[4];
    /* 0x230 */ int (*callback_230)();
    /* 0x234 */ unsigned char pad_234[0x4];
    /* 0x238 */ int (*callback_238)();
    /* 0x23C */ unsigned char pad_23C[0x8];
    /* 0x244 */ int (*callback_244)();
    /* 0x248 */ int (*callback_248)();
    /* 0x24C */ unsigned char pad_24C[8];
    /* 0x254 */ void (*anyone_now_ang_get)(int);
    /* 0x258 */ void (*callback_258)(int); /* anyone_now_pos_get */
    /* 0x25C */ unsigned char pad_25C[0x8];
    /* 0x264 */ int (*callback_264)();
    /* 0x268 */ unsigned char pad_268[4];
    /* 0x26C */ int (*callback_26C)();
    /* 0x270 */ int (*callback_270)();
    /* 0x274 */ unsigned char pad_274[0x4];
    /* 0x278 */ int (*fukidasi_set)();
    /* 0x27C */ int (*callback_27C)();
    /* 0x280 */ int (*play_sound)();
    /* 0x284 */ unsigned char pad_284[0x8];
    /* 0x28C */ int (*callback_28C)();
    /* 0x290 */ int (*callback_290)();
    /* 0x294 */ unsigned char pad_294[0x2C];
    /* 0x2C0 */ int (*callback_2C0)();
    /* 0x2C4 */ struct Node *(*psn_lookable_get)(short);
    /* 0x2C8 */ unsigned char pad_2C8[4];
    /* 0x2CC */ int (*callback_2CC)();
    /* 0x2D0 */ int (*callback_2D0)();
    /* 0x2D4 */ int (*callback_2D4)();
    /* 0x2D8 */ void (*came_bright_set)(unsigned int);
    /* 0x2DC */ unsigned char pad_2DC[4];
    /* 0x2E0 */ int (*equip_item)(int, int);
    /* 0x2E4 */ void (*set_packed_flag)(int, int);
    /* 0x2E8 */ unsigned char pad_2E8[4];
    /* 0x2EC */ int (*callback_2EC)();
    /* 0x2F0 */ unsigned char pad_2F0[4];
    /* 0x2F4 */ int (*callback_2F4)();
    /* 0x2F8 */ int (*callback_2F8)(); /* event service receiving the selected pair of signed town-event arguments */
    /* 0x2FC */ unsigned char pad_2FC[0x10];
    /* 0x30C */ int (*callback_30C)();
    /* 0x310 */ int (*callback_310)();
    /* 0x314 */ unsigned char pad_314[0x1C];
    /* 0x330 */ int (*callback_330)();
    /* 0x334 */ int (*callback_334)();
    /* 0x338 */ unsigned char pad_338[8];
    /* 0x340 */ int (*callback_340)();
    /* 0x344 */ int (*callback_344)();
} TownServiceTable;

#endif
