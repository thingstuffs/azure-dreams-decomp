#ifndef DUNGEON_STALE_BANK_IMPORTS_H
#define DUNGEON_STALE_BANK_IMPORTS_H
/*
 * Imports of the seven stale DUNGEON banks bank_129b000 to bank_12bf000 (the old Beldo code under
 * src/dungeon/monster/beldo_old). They were linked 0x1000 below the regular bank slots and against an older
 * dungeon engine, so their engine calls land in the middle of functions of the released engine. The prefix
 * beldo_old_ marks a routine of that older engine; the word after it is the function of the released engine
 * that it corresponds to. The comment beside each declaration gives the address in the older engine, which the
 * calls keep, and then the address of the released function.
 * foreign-program: dungeon 0x129B000-0x12C5000
 */
#include "common.h"
#include "shared/vector.h"

struct ActorRecord;
struct SpritePartCommand;
struct SpriteFrameState;
/* 0x8003DA40, not certain: probably now 0x8003DE58 */
struct SpritePartCommand *beldo_old_get_sprite_attachment_offset(struct SpritePartCommand *, struct SpriteFrameState *,
                                                                 SVECTOR *, s16);
void beldo_old_advance_sprite_animation_and_textures(void *); /* 0x80047454, now 0x800478B8 */
s16 beldo_old_move_actor_after_in_turn_order(void *, void *); /* 0x80098F70, now 0x8009A180 */
void beldo_old_set_tile_flags_or_count_occupant(s32, s32, s32); /* 0x8009900C, now 0x8009A21C */
void beldo_old_update_map_cell_flags_with_item_limit(s32, s32, u16); /* 0x800991C0, now 0x8009A3D0 */
s16 beldo_old_check_diagonal_side_height(s32, s32, s32, s16); /* 0x80099330, now 0x8009A540 */
/* 0x800996B0, now 0x8009A8C0 */
s16 beldo_old_check_directional_move_and_terrain(s16, struct SpriteFrameState *, struct ActorRecord *, s32);
s16 beldo_old_compare_monster_neighbor_values(s32, s32, s32, s32); /* 0x8009EB6C, now 0x8009FD7C */
s16 beldo_old_get_actor_height_difference(struct ActorRecord *, struct ActorRecord *); /* 0x8009EF24, now 0x800A0134 */
void *beldo_old_find_valid_monster_neighbor(void *, u8, u8); /* 0x8009F09C, now 0x800A02AC */
void *beldo_old_place_actor_at_directional_neighbor(void *, u8, u8, s16); /* 0x8009F2E0, now 0x800A04F0 */
s16 beldo_old_get_rounded_facing_and_rounding_flag(s32, s32, s32, s32, u16 *); /* 0x8009F608, now 0x800A0818 */
/* 0x8009FB34, now 0x800A0E6C */
void beldo_old_select_actor_route_target(struct SpriteFrameState *, s32, struct ActorRecord *, u16 *);
void beldo_old_update_actor_proximity_flag(void *, void *, s32, s32, void *); /* 0x800A06B4, now 0x800A19E4 */
void beldo_old_play_sound_if_enabled(s32); /* 0x800A4398, now 0x800A56E0 */
s32 beldo_old_generate_random_value(void); /* 0x800A59E8, now 0x800A6D30 */
void beldo_old_update_actor_status_and_food(void *); /* 0x800A86C4, now 0x800A9A0C */
s16 beldo_old_sample_terrain_surface_height(s32, s32, s16); /* 0x800BB784, not certain: probably now 0x800BCB04 */
/* --- end of imports --- */

#endif
