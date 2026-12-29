#ifndef DUNGEON_STALE_BANK_IMPORTS_H
#define DUNGEON_STALE_BANK_IMPORTS_H
/*
 * Imports of the seven stale DUNGEON banks bank_129b000 to bank_12bf000 (the old Beldo code under
 * src/dungeon/monster/beldo_old). They were linked 0x1000 below the regular bank slots and against an older
 * dungeon engine, so their engine calls land in the middle of functions of the released engine. Each import
 * is declared once under its address name (the bytes need it), and the comment beside it names the function
 * of the current engine that it corresponds to.
 * foreign-program: dungeon 0x129B000-0x12C5000
 */
#include "common.h"
#include "shared/vector.h"

/* --- imports: one declaration per address --- */
struct ActorRecord;
struct SpritePartCommand;
struct SpriteFrameState;
struct SpritePartCommand *func_8003DA40(struct SpritePartCommand *, struct SpriteFrameState *, SVECTOR *, s16);   /* probably now get_sprite_attachment_offset at 0x8003DE58 */
void func_80047454(void *);   /* now advance_sprite_animation_and_textures at 0x800478B8 */
s16 func_80098F70(void *, void *);   /* now move_actor_after_in_turn_order at 0x8009A180 */
void func_8009900C(s32, s32, s32);   /* now set_tile_flags_or_count_occupant at 0x8009A21C */
void func_800991C0(s32, s32, u16);   /* current update_map_cell_flags_with_item_limit (0x8009A3D0, +0x1210) */
s16 func_80099330(s32, s32, s32, s16);   /* now check_diagonal_side_height at 0x8009A540 */
s16 func_800996B0(s16, struct SpriteFrameState *, struct ActorRecord *, s32);   /* now check_directional_move_and_terrain at 0x8009A8C0 */
s16 func_8009EB6C(s32, s32, s32, s32);   /* now compare_monster_neighbor_values at 0x8009FD7C */
s16 func_8009EF24(struct ActorRecord *, struct ActorRecord *);   /* now get_actor_height_difference at 0x800A0134 */
void *func_8009F09C(void *, u8, u8);   /* now find_valid_monster_neighbor at 0x800A02AC */
void *func_8009F2E0(void *, u8, u8, s16);   /* now place_actor_at_directional_neighbor at 0x800A04F0 */
s16 func_8009F608(s32, s32, s32, s32, u16 *);   /* now get_rounded_facing_and_rounding_flag at 0x800A0818 */
void func_8009FB34(struct SpriteFrameState *, s32, struct ActorRecord *, u16 *);   /* now select_actor_route_target at 0x800A0E6C */
void func_800A06B4(void *, void *, s32, s32, void *);   /* now update_actor_proximity_flag at 0x800A19E4 */
void func_800A4398(s32);   /* now play_sound_if_enabled at 0x800A56E0 */
s32 func_800A59E8(void);   /* now generate_random_value at 0x800A6D30 */
void func_800A86C4(void *);   /* now update_actor_status_and_food at 0x800A9A0C */
s16 func_800BB784(s32, s32, s16);   /* probably now sample_terrain_surface_height at 0x800BCB04 */
/* --- end of imports --- */

#endif
