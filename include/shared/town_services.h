#ifndef SHARED_TOWN_SERVICES_H
#define SHARED_TOWN_SERVICES_H
#include "shared/game_state.h"

/* The town's services: the table of routines that the town scripts call by number, also reached from the scene
 * code through town_scene_root->services. It is data of the town at 0x800D3CC8 (town_scene_service_callbacks);
 * offset / 4 is the number of the script call (+0x280 play_sound is call 160, SD_Call), and a member carries the
 * developers' name of that call where it is known (+0x04C is call 19, +0x228 call 138). Members are described up
 * to +0x350; the whole size is not known.
 * A member with a parameter list takes what every call through it passes: integers as int (the routine behind
 * it may take fewer or narrower ones) and pointers as passed. An empty parameter list remains where the calls
 * through a member pass different argument counts or different kinds of value at one position.
 * A member returns what its routine returns; +0x330 and +0x334 return int where the routines return u8, because the
 * callers take the whole word. Three members are int although the routine sets no result (+0x230, +0x248, +0x2C8):
 * with an int member the present text of five callers gives the code (set_user_name_win_to_ticket_count;
 * nudge_scene_y_in_state_two, set_scene_x_beside_mia_when_facing_three, snap_player_beside_actor;
 * start_casino_slot_and_update_flags), with a void member no text tried does. Any void member could as well have
 * been int: the code does not tell. */
struct DungeonItemEntry;
struct InputRecord;
struct MotionSource;
struct ObjectNodeHeader;
struct ObjectPosition;

typedef void (*TownChangeMapCallback)(struct InputRecord *input);

typedef struct TownServiceTable {
    /* 0x000 */ unsigned char pad_000[0x3C];
    /* 0x03C */ s32 (*town_map_set)(u8 *entries, s32 entry_count); /* entry 15, S_town_map_set */
    /* 0x040 */ unsigned char pad_040[0x4];
    /* 0x044 */ int (*town_map_del)(int);
    /* 0x048 */ s32 (*CheckBuildBuildingLandNo)(s32 record_key, u8 *slots_out); /* entry 18, S_CheckBuildBuildingLandNo */
    /* 0x04C */ void (*BuildLandBuilding)(int lot, int building_id);
    /* 0x050 */ int (*get_item_buy_money)(struct DungeonItemEntry *);
    /* 0x054 */ int (*rand_sn)(int limit);
    /* 0x058 */ unsigned char pad_058[0x10];
    /* 0x068 */ struct ObjectNodeHeader *(*open_shop)(int, int, int, struct DungeonItemEntry *);
    /* 0x06C */ int (*get_item_sell_money)(struct DungeonItemEntry *);
    /* 0x070 */ int (*CheckBuildBuildingLand)(int);
    /* 0x074 */ struct DungeonItemEntry *(*plt_carry_on_chk_ext)(int);
    /* 0x078 */ void (*plt_carry_item_del_ext)(int);
    /* 0x07C */ void (*copy_monster_to_slot)(int, struct DungeonItemEntry *, TownSlotSnapshot *, signed char);
    /* 0x080 */ void (*load_name_window)(int);
    /* 0x084 */ void (*set_no_change_seq)(int);
    /* 0x088 */ void (*mascot_anime_chg)(int);
    /* 0x08C */ unsigned char pad_08C[0xDC];
    /* 0x168 */ void (*assert_printf)(const char *, ...); /* diagnostic/count-report service; scene builders pass their resulting record counts */
    /* 0x16C */ unsigned char pad_16C[0x8];
    /* 0x174 */ void (*assert_exit)(int);
    /* 0x178 */ unsigned char pad_178[0x18];
    /* 0x190 */ void (*scr_func_sn_casino)(int);
    /* 0x194 */ unsigned char pad_194[0x54];
    /* 0x1E8 */ void (*reserve_twch_load)(int);
    /* 0x1EC */ void (*start_keima_func)(void);
    /* 0x1F0 */ void (*start_keima2_func)(void);
    /* 0x1F4 */ void (*reserve_tw_mon_load)(int);
    /* 0x1F8 */ unsigned char pad_1F8[0x10];
    /* 0x208 */ void (*tcame_chase_set)(int);
    /* 0x20C */ void (*tcame_chase2_set)(int); /* both chase reset paths pass zero */
    /* 0x210 */ unsigned char pad_210[4];
    /* 0x214 */ void (*tcame_return)(int); /* called before tcame_chase2_set in reset_town_camera_chase */
    /* 0x218 */ TownChangeMapCallback change_map;
    /* 0x21C */ void (*door_open_demo_set)();
    /* 0x220 */ struct DungeonItemEntry *(*set_item_w0)(signed char item_id, signed char item_kind, signed char amount,
                                                        signed char flags);
    /* 0x224 */ void (*tcame_chase_fix)(struct ObjectPosition *);
    /* 0x228 */ void (*tcame_chase_fix_reset)(struct ObjectPosition *); /* the routine takes nothing; one caller hands it a position all the same */
    /* 0x22C */ unsigned char pad_22C[4];
    /* 0x230 */ int (*set_user_name_win)(int);
    /* 0x234 */ unsigned char pad_234[0x4];
    /* 0x238 */ int (*tw_sd_sq_ld_call)(int, int);
    /* 0x23C */ unsigned char pad_23C[0x8];
    /* 0x244 */ void (*player_now_ang_get)(int);
    /* 0x248 */ int (*player_now_pos_get)(int);
    /* 0x24C */ unsigned char pad_24C[8];
    /* 0x254 */ void (*anyone_now_ang_get)(int);
    /* 0x258 */ void (*anyone_now_pos_get)(int person_id);
    /* 0x25C */ unsigned char pad_25C[0x8];
    /* 0x264 */ void (*mia_storker_set)(int, int, int, int);
    /* 0x268 */ void (*door_atari_on_off)(struct InputRecord *map_change, int collision_enabled); /* called with scene_handler_request_record and 1 */
    /* 0x26C */ int (*strcmp)(unsigned char *, char *);
    /* 0x270 */ int (*event_tori_in)(struct MotionSource *);
    /* 0x274 */ unsigned char pad_274[0x4];
    /* 0x278 */ void (*fukidasi_set)(int, int, int, int);
    /* 0x27C */ void (*pool_clut_store)(int);
    /* 0x280 */ short (*play_sound)(int);
    /* 0x284 */ unsigned char pad_284[0x8];
    /* 0x28C */ void (*p_came_set)(int);
    /* 0x290 */ void (*p_came_rotset)(int);
    /* 0x294 */ unsigned char pad_294[0x10];
    /* 0x2A4 */ void (*town_movie3_call)(int); /* entry 169, FNO_town_movie3_call; the scene caller passes 0 */
    /* 0x2A8 */ unsigned char pad_2A8[0x18];
    /* 0x2C0 */ void (*start_gym_func)(void);
    /* 0x2C4 */ struct ObjectNodeHeader *(*psn_lookable_get)(short);
    /* 0x2C8 */ int (*scr_func_sn_casino_slot)(int); /* called with zero on slot setup */
    /* 0x2CC */ int (*koya_into_exe)(int);
    /* 0x2D0 */ void (*town_map_mod_yorozu_item)();
    /* 0x2D4 */ int (*get_player_homerank)(int);
    /* 0x2D8 */ void (*came_bright_set)(unsigned int);
    /* 0x2DC */ void (*chg_map_second_house_sel)(int);
    /* 0x2E0 */ int (*equip_item)(int, int);
    /* 0x2E4 */ void (*set_packed_flag)(int, int);
    /* 0x2E8 */ unsigned char pad_2E8[4];
    /* 0x2EC */ void (*town_rain_in)(int, int);
    /* 0x2F0 */ unsigned char pad_2F0[4];
    /* 0x2F4 */ void (*town_se_reserve)(int, int);
    /* 0x2F8 */ void (*town_seq_reserve)(int, int); /* event service receiving the selected pair of signed town-event arguments */
    /* 0x2FC */ struct DungeonItemEntry *(*get_target_itemp)(int); /* returns the item of the selected object, or null */
    /* 0x300 */ int (*sarch_koyaw_free)(int);
    /* 0x304 */ void (*trget_psn_ang_set)(int, int); /* receives a matched entry's value id and its selected value */
    /* 0x308 */ unsigned char pad_308[4];
    /* 0x30C */ int (*town_sd_sq_callagain_sub)(int);
    /* 0x310 */ int (*tw_sd_sq_ld_call_sub)(int, int, int);
    /* 0x314 */ s16 *(*town_map_mod_read_p)(int, int); /* returns a halfword the home event selection stores 0x25 through */
    /* 0x318 */ unsigned char pad_318[0x18];
    /* 0x330 */ int (*akichi_vivian_chk)(int);
    /* 0x334 */ int (*event_fountain_chk)(int);
    /* 0x338 */ unsigned char pad_338[8];
    /* 0x340 */ void (*town_sd_se_load_init)(int);
    /* 0x344 */ void (*door_open_demo_set_sub)();
    /* 0x348 */ unsigned char pad_348[8];
    /* 0x350 */ int (*serch_item_plown)(int, int); /* event opcode dispatch tests its result before setting flags */
} TownServiceTable;

#endif
