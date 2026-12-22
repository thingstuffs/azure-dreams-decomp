#ifndef DUNGEON_RESOURCE16_SLOT0_H
#define DUNGEON_RESOURCE16_SLOT0_H

#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/dungeon_effect_status.h"
#include "dungeon/monster/action_entries.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
struct ObjectPosition;
#include "common.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/def_table.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/motion.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "engine/texture.h"
#include "dungeon/actor/status.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/monster/cyclone.h"
#include "sdk/abs.h"

struct SpriteFrameState;
struct ObjectPosition;










/* Lifetime, angle, center and radius shared by the angled-source updater. */
typedef struct AngledSourceEffectBody {
    /* PAD: Bytes 0x03-0x19, 0x1C-0x1D, 0x22-0x3F keep the body layout. Nothing uses them after the node is cleared. */
    u8 base_red;
    u8 base_green;
    u8 base_blue;
    u8 pad_03[0x17];
    s16 lifetime;
    u8 pad_1C[0x2];
    s16 angle;
    s16 radius;
    u8 pad_22[0x1E];
    s32 center_x;
    s32 center_y;
} AngledSourceEffectBody;








s32 Control_CD();
s32 generate_random_value(void);
struct ActorRecord;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);
void cycle_map_cell_flags(s16 x, s16 y, u16 flags);
void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
s32 update_actor_proximity_flag(struct SpriteFrameState *sprite, ActorRecord *actor, s32 lower_limit, s32 upper_limit, s8 *result);
s16 get_actor_height_difference(ActorRecord *left_actor, ActorRecord *right_actor);
s16 check_diagonal_side_height(s32 direction, s16 tile_x, s16 tile_y, s16 height);
s32 check_directional_move_and_terrain(u32, void *, ActorRecord *, u16);
ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance, ActorRecord *target);
s16 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct ObjectNodeHeader;

#include "engine/cd.h"

s32 get_entity_effect_value(ActorRecord *actor, s32 effect_id);
s32 func_80042900(ActorRecord *entry, s32 effect_id);
s32 get_tile_chebyshev_distance(void *, void *);


s32 interpolate_actor_to_terrain_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
#include "engine/graphics.h"
s32 lookup_masked_byte_table(ActorRecord *actor);
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
extern u8 clown_direction_frames[];
extern u8 clown_alt_direction_frames[];
extern ActorActionHandler clown_callbacks[];
extern u8 clown_hurt_direction_frames[];
extern u8 clown_spell_direction_frames[];
extern u8 clown_reset_direction_frames[];
extern u8 clown_attack_direction_frames[];
extern u8 clown_frame_set[];
extern u8 clown_defeat_direction_frames[];
extern u8 clown_frame_set_1[];
extern s16 clown_fade_count;
#include "dungeon/effect/sprite/shared_entries.h"
#include "engine/node.h"
extern void *clown_transition_sprite_source;
extern u8 dungeon_resource_buffer[];
extern u32 clown_image_commands[];
extern s32 clown_cd_effect_resource_offsets[];
extern u8 clown_image_load_done;
extern u8 clown_effect_load_done;
void *spawn_clown_actor(s16 spawn_flags, s32 attr_a, s32 attr_b, s32 attr_c);
void update_clown_actor(ActorRecord *entity, struct ObjectPosition *motion, SpriteFrameState *sprite);
void dispatch_clown_actions(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *creature);
void advance_clown_path_step(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);
void choose_clown_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);
s32 try_clown_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_clown_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *actor);
s32 relink_clown_path(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
void finish_clown_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *source, ActorRecord *actor);
void finish_clown_linked_motion(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);

void update_overlay_object_action(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *actor);
void damp_actor_motion_and_recenter(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void remove_defeated_clown(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void shrink_hopping_clown(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_clown_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_clown_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_clown_status_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_state);
void advance_clown_mp_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *entity);
void update_clown_parent_motion(ActorRecord *body, ObjectPosition *action, SpriteFrameState *entity, ActorRecord *map_object);
void finish_clown_thrown_travel(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void finish_clown_terrain_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_clown_spinning_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_clown_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_clown_fade_in(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_clown_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
s32 project_clown_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite, s32 unused);
void update_expanding_spiral_effect(AngledSourceEffectBody *effect, ObjectPosition *position, struct SpriteFrameState *sprite);
void create_angled_source_effect(
    ActorRecord *source, struct ObjectPosition *origin, SpriteFrameState *unused_sprite, ActorRecord *subject, s16 angle, u16 depth_offset);
void wait_for_clown_action_slot(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor);
void fade_entity_colors_to_neutral(MonsterTintTransition *entity, ObjectPosition *unused_position, SpriteFrameState *sprite);


void finish_actor_action_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *anim, ActorRecord *actor);

/* Functions and data declared for other files. */
void *spawn_clown_slot_d(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_value);

void clown_object_callback_3(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);


/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum ClownState {
    CLOWN_STATE_REPLACEMENT = 0x17, /* replaced by another monster */
};

#endif
