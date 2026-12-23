#ifndef DUNGEON_DUNGEON_SETUP_H
#define DUNGEON_DUNGEON_SETUP_H
#include "dungeon/level/monster_spawn.h"
#include "dungeon/player/item.h"
#include "dungeon/player/saved_held_item_data.h"
#include "engine/audio/data.h"
#include "dungeon/globals.h"
#include "sdk/libgte.h"
#include "dungeon/level.h"
#include "dungeon/level/scripted_boundary.h"
#include "dungeon/level/sprite_bundle_data.h"
#include "dungeon/player/camera_depth_presets_data.h"
#include "dungeon/player/camera_pitch_presets_data.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "engine/texture/sprite_resource_base_data.h"

struct ObjectPosition;
#include "common.h"
#include "dungeon/actor/pending_marked_actor_count_data.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/held_item_kind_data.h"
#include "shared/dungeon_floor.h"
#include "m2c_compat.h"
#include "shared/runtime_dispatch.h"
#include "shared/sys_flags.h"
#include "shared/tile_object.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "slus/menu_count_template.h"
#include "slus/data.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "sdk/rand.h"
extern FloorMonsterSpawn monster_spawn_records[];
extern u8 dungeon_music_restart_pending[16];
#include "dungeon/level/generation_cell.h"
void *bzero(void *, s32);
extern s32 deepest_floor_alias;
extern M2C_UNK dungeon_setup_file_entry_0;
extern M2C_UNK dungeon_setup_file_entry_1;
extern M2C_UNK dungeon_setup_file_entry_2;
extern M2C_UNK dungeon_setup_file_entry_3;
extern M2C_UNK dungeon_setup_file_entry_5;
extern M2C_UNK dungeon_setup_file_entry_4;
#include "dungeon/actor/effect/effect.h"
#include "dungeon/data.h"
#include "dungeon/actor/entity_resource_read_complete.h"
extern u8 dungeon_resource_buffer[];
extern void clear_floor_resource_state_table(void);
#include "dungeon/actor/effect.h"
#include "engine/item.h"
extern void pack_tagged_resource_descriptor(s32, void *, void *, s32);
#include "modules/control_cd.h"
extern void invalidate_four_sprite_resource_slots(void);
extern s32 tower_entry_count_alias;
#include "dungeon/player/button_latch_data.h"
extern s32 D_800E3D1C;
#include "dungeon/player/familiar_record.h"
#include "engine/node/registration.h"
#include "slus/utility_hooks.h"
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
#include "engine/texture.h"
extern s32 get_entity_effect_value(void *, s32);
#include "shared/sprite_source.h"
#include "dungeon/effect/tracked_sprite.h"
extern s8 find_active_rect_containing_point(s32, s32, void *, u16); /* Unprototyped: retail call passes more arguments than the callee reads */
struct PlayerRecord;
struct SpriteFrameState;
void update_player_and_actor_turns(struct PlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);
#include "dungeon/player/attack_frame_data.h"
#include "dungeon/player/input.h"
extern u8 monster_resource_cache_slots[];
struct GameView;
static __inline__ void set_light_vectors(struct GameView *view_state, s16 x, s16 y);
void init_dungeon_view(void);
void initialize_floor_generation_state(void);
void reset_dungeon_runtime_state(void);
void initialize_dungeon_floor_state(void);
void initialize_dungeon_actor(void);
void apply_tile_flags_to_rectangle(s16 start_x, s16 start_y, s16 width, s16 height);
void initialize_dungeon_record_kinds(void);
void initialize_dungeon_region_records(void);
void clear_dungeon_state_bytes(void);
void clear_shared_state_values(void);
void init_koh_properties_and_entry_tables(void);
void clear_dungeon_progress_state(void);
void initialize_random_effect_position(struct ObjectPosition *target_position, s16 base_offset);
#include "dungeon/effect.h"
#endif
