#ifndef DUNGEON_RESOURCE07_SLOT0_H
#define DUNGEON_RESOURCE07_SLOT0_H
struct ActorRecord;
#include "engine/node/registration.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/grineut/path_motion.h"
struct ObjectPosition;
#include "common.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/def_table.h"
#include "records/Rec_func_80172CC0_arg0.h"
#include "records/Rec_func_800AA258_arg2.h"
#include "records/Rec_func_801736F4_arg0.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/status.h"
#include "engine/texture.h"

typedef s32 R07_80170854_M2C_UNK;




typedef ActorActionHandler R07_80170A28_EntityCallback;
typedef struct R07_80170A28_S_80170A28_0 {
    u8 pad_00[0x4];
    s8 unk_04;
    u8 pad_05[0xF];
    u16 unk_14;
    u8 pad_16[0xE];
    u8 unk_24;
    u8 unk_25;
    u8 pad_26[0x6];
    u8 * unk_2C;
} R07_80170A28_S_80170A28_0;
typedef struct R07_80170E54_S_80170E54_2 {
    u8 pad_00[0x8];
    void * unk_08;
    void * unk_0C;
    void * unk_10;
    u16 unk_14;
    u8 pad_16[0xE];
    u16 unk_24;
    u8 unk_26;
    u8 pad_27[0x5];
    u8 *unk_2C;
    u8 pad_30[0x8B];
    u8 unk_BB;
} R07_80170E54_S_80170E54_2;
typedef struct R07_80170E54_S_80170E54_9 {
    u8 pad_00[0x2];
    u16 unk_02;
    u8 pad_04[0x2];
    u16 unk_06;
    u8 pad_08[0x2];
    u16 unk_0A;
} R07_80170E54_S_80170E54_9;
typedef struct R07_80171570_S_80171570_3 {
    u8 pad_00[0x74];
    u8 unk_74;
    u8 pad_75[0x7];
    u8 unk_7C;
} R07_80171570_S_80171570_3;



typedef struct R07_80172CC0_S_80172CC0_1_pre {
    u8 * unk_00;
    u8 pad_04[0x10];
} R07_80172CC0_S_80172CC0_1_pre;
typedef struct R07_80172CC0_S_80172CC0_2 {
    u8 pad_00[0x24];
    u8 unk_24;
    u8 unk_25;
} R07_80172CC0_S_80172CC0_2;



s32 generate_random_value(void);
s16 set_or_clear_actor_status_slot(ActorRecord *owner, s8 id, s8 value);
void initialize_actor_sprite_and_animation(void *entity, void *position, SpriteFrameState *sprite, s32 init_flags);

void advance_sprite_animation_and_textures(void *entity);
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
s16 sample_terrain_surface_height();
s32 resolve_record_orientation_or_fallback();
void func_80047784(void *object_data, s16 table_index, s16 entry_index);
s16 check_entity_relation(ActorRecord *entry, ActorRecord *anchor);
#include "dungeon/item/find_active_rect_containing_point_api.h"
void update_actor_status_and_mp(ActorRecord *entity);
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);
void begin_actor_move_to_target_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void cycle_map_cell_flags(s16 x, s16 y, u16 flags);
void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
s32 check_movement_clearance_and_height();
s32 update_actor_proximity_flag(void *source, ActorRecord *state, s32 lower_limit, s32 upper_limit, s8 *result);
s16 get_actor_height_difference(ActorRecord *left_record, ActorRecord *right_record);
s16 check_diagonal_side_height(s32 direction, s16 tile_x, s16 tile_y, s16 height);
struct Ent *prepare_directional_attack();
u32 check_entity_interaction_compatibility();
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct S_80047738;
s32 update_actor_movement_to_tile(ActorRecord *move_state, void *motion, void *target_tile, ActorRecord *actor);
void spend_actor_mp(ActorRecord *entity, s32 base_reduction);

#include "engine/cd.h"
#include "dungeon/effect/particle.h"
s32 update_actor_hop_and_shrink(struct ActorRecord *animation, struct ObjectPosition *motion, SpriteFrameState *scale, struct ActorRecord *render);

s32 get_entity_effect_value(ActorRecord *entry, s32 effect_id);
s32 func_80042900(ActorRecord *entry, s32 effect_id);
void func_80042B68(ActorRecord *owner, s8 match_type);
s32 get_tile_chebyshev_distance();

s32 update_actor_transform_from_parent();
s32 interpolate_actor_to_terrain_tile();
s32 update_spinning_actor_fall();
s32 update_actor_fade_in(ActorRecord *object, ObjectPosition *unused, SpriteFrameState *effect);
extern u8 grineut_frame_set_1[];
extern u8 grineut_alt_direction_frames[];
extern u8 D_80174198[];
extern u8 griffon_object_callback[];
extern u8 grineut_frame_set_3[];
extern u8 grineut_frame_set_4[];
extern u8 grineut_frame_set_2[];
extern u8 grineut_move_direction_frames[];
extern u8 grineut_frame_set_5[];
extern u8 grineut_frame_set_6[];
extern u8 grineut_frame_set[];
extern u8 D_80174170[];
extern u8 D_80174180[];
extern u8 D_80174178[];
void *spawn_grineut(s16 kind_flags, s16 byte_24, s16 byte_25, s16 value_0a);
void update_grineut_motion_and_facing(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *part);
void dispatch_grineut_actions(ActorRecord *record, ObjectPosition *entity, SpriteFrameState *object, ActorRecord *other_entity);
void choose_grineut_move(ActorRecord *move_data, ObjectPosition *context, SpriteFrameState *position_data, ActorRecord *actor_data);
void begin_grineut_backstep(ActorRecord *effect, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *source);
s32 try_grineut_attack(ActorRecord *action_state, ObjectPosition *motion_param, SpriteFrameState *sprite, ActorRecord *actor);
void begin_grineut_attack(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor);
s32 relink_grineut_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
void move_grineut_to_tile(ActorRecord *state, ObjectPosition *context, SpriteFrameState *source, ActorRecord *target);
void hop_grineut_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_grineut_linked_motion(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void advance_grineut_attack_step(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void cast_grineut_targeted_spell(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void settle_directional_motion_at_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void remove_defeated_grineut(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void shrink_hopping_grineut(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void advance_grineut_removal(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void grow_hopping_grineut(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void update_sleeping_grineut(ActorRecord *controller, ObjectPosition *actor_index, SpriteFrameState *sprite, ActorRecord *actor);
void wait_for_grineut_mp(ActorRecord *controller, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);
void update_grineut_parent_motion(ActorRecord *actor, ObjectPosition *action, SpriteFrameState *entity, ActorRecord *map_object);
void update_thrown_grineut(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void settle_grineut_on_tile(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void update_spinning_grineut_fall(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void fade_in_grineut(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void resolve_grineut_floor_trap(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void propagate_grineut_action_flag(ActorRecord *state, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);




void settle_directional_motion_variant(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);


void update_directional_movement_and_center(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *actor, ActorRecord *entity);



void decelerate_directional_motion_and_center(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void settle_directional_actor_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void settle_entity_after_directional_motion(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void update_directional_motion_and_tile_alignment(void *action, ObjectPosition *motion, SpriteFrameState *actor, void *entity);

void *spawn_grineut(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

extern u8 grineut_slot_b_action_callback;
extern u8 grineut_slot_b_defeat_direction_frames[];
extern u8 grineut_slot_e_defeat_direction_frames[];
extern u8 grineut_slot_e_direction_frames[];
extern u8 grineut_slot_e_sleep_direction_frames[];
#endif
