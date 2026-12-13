#ifndef DUNGEON_OVL_16B08_LOCAL_H
#define DUNGEON_OVL_16B08_LOCAL_H
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/action_handler_tables_data.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "records/Rec_func_8009431C_arg0.h"
struct TownPlayerRecord;
struct SpriteFrameState;
void dispatch_selected_entry_if_nonzero();
extern void update_movement_and_expire_state(void);
extern s32 type_three_action_handler_table[];
void play_sound_by_height_range(void);
extern void update_actor_and_dispatch_state(struct TownPlayerRecord *, ObjectPosition *, struct SpriteFrameState *);
extern s32 action_state_direction_frames[];
extern void update_airborne_object_with_land_timer(struct TownPlayerRecord *state, ObjectPosition *entity, SpriteFrameState *context);
extern void update_countdown_and_fallback(struct TownPlayerRecord *, ObjectPosition *, SpriteFrameState *);
extern s32 D_800D00C0[];
extern void update_airborne_object_with_land_effects(struct TownPlayerRecord *player, ObjectPosition *object, struct SpriteFrameState *update_arg);
void store_input_angle(struct TownPlayerRecord *record_arg);
extern void update_actor_movement_actions(struct TownPlayerRecord *, ObjectPosition *, SpriteFrameState *);
extern s32 movement_action_direction_frames[];
s16 SD_Call(int flags);
extern void update_actor_input_actions(struct TownPlayerRecord *, ObjectPosition *, SpriteFrameState *);
extern s32 input_action_direction_frames[];
extern s32 interaction_fallback_entries[];
extern void dispatch_actor_interaction_with_fallback(void);
extern void update_actor_with_interaction_state(struct TownPlayerRecord *controller, ObjectPosition *entity, SpriteFrameState *context);
extern s32 counted_action_handler_table[];
#include "town/player/interaction_updates.h"
extern s32 position_interaction_direction_frames[];
extern void update_town_object_from_input(struct TownPlayerRecord *player, ObjectPosition *object, struct SpriteFrameState *sprite);
extern s32 input_object_direction_frames[];
extern s32 threshold_interaction_entries[];
extern void update_threshold_object_with_interaction(void);
extern void update_actor_movement_with_radial_effects(struct TownPlayerRecord *object_id, ObjectPosition *object, struct SpriteFrameState *sprite);
extern void update_ground_countdown_unless_busy(struct TownPlayerRecord *state, ObjectPosition *object, struct SpriteFrameState *sprite);
extern void update_actor_interaction_actions(struct TownPlayerRecord *self_arg, ObjectPosition *target_arg, SpriteFrameState *sprite);
void initialize_action_object_type_three(struct TownPlayerRecord *record, void *ptr, struct SpriteFrameState *sprite);
void initialize_actor_action_state(struct TownPlayerRecord *record, ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_threshold_interaction_action(struct TownPlayerRecord *record, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void initialize_action_object_type_six(struct TownPlayerRecord *record, void *ptr, struct SpriteFrameState *sprite);
void initialize_action_object(struct TownPlayerRecord *record, ObjectPosition *ptr, struct SpriteFrameState *sprite);
void initialize_movement_actions(struct TownPlayerRecord *record, s32 setup_arg, struct SpriteFrameState *sprite, s32 setup_extra);
void initialize_action_object_and_play_sound(struct TownPlayerRecord *record, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_interaction_fallback_action(struct TownPlayerRecord *state, ObjectPosition *unused, SpriteFrameState *context);
void initialize_action_object_with_counter(struct TownPlayerRecord *record, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_actor_movement_interaction_action(struct TownPlayerRecord *state, ObjectPosition *unused, void *context);
void initialize_actor_position_interaction_action(struct TownPlayerRecord *record, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_input_driven_scene_object(struct TownPlayerRecord *record, ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_threshold_interaction_object(struct TownPlayerRecord *record, void *unused, void *context);
void init_radial_effects_action(struct TownPlayerRecord *record, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_busy_checked_countdown_action(struct TownPlayerRecord *state, ObjectPosition *argument, struct SpriteFrameState *sprite);
void install_actor_interaction_handler(struct TownPlayerRecord *record);
#endif
