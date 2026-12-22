#ifndef DUNGEON_OVL_16B08_LOCAL_H
#define DUNGEON_OVL_16B08_LOCAL_H
#include "shared/town_handler_entries.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/action_handler_tables_data.h"
#include "shared/town_object.h"
#include "shared/entity.h"
struct TownPlayerRecord;
struct SpriteFrameState;
#include "shared/town_handler.h"
extern void update_movement_and_expire_state(void);
s16 SD_Call(int flags);
extern u8 *interaction_fallback_entries[];
extern void dispatch_actor_interaction_with_fallback(void);
#include "town/player/interaction_updates.h"
extern u8 *threshold_interaction_entries[];
extern void update_threshold_object_with_interaction(void);
extern void update_actor_movement_with_radial_effects(struct TownPlayerRecord *object_id, ObjectPosition *object, struct SpriteFrameState *sprite);
void initialize_action_object_type_three(struct TownPlayerRecord *record, void *ptr, struct SpriteFrameState *sprite);
void initialize_actor_action_state(struct TownPlayerRecord *record, ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_threshold_interaction_action(struct TownPlayerRecord *record, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void initialize_action_object_type_six(struct TownPlayerRecord *record, ObjectPosition *ptr, struct SpriteFrameState *sprite);
void initialize_action_object(struct TownPlayerRecord *record, ObjectPosition *ptr, struct SpriteFrameState *sprite);
void initialize_movement_actions(struct TownPlayerRecord *record, s32 setup_arg, struct SpriteFrameState *sprite, s32 setup_extra);
void initialize_action_object_and_play_sound(struct TownPlayerRecord *record, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_action_object_with_counter(struct TownPlayerRecord *record, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_actor_position_interaction_action(struct TownPlayerRecord *record, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_input_driven_scene_object(struct TownPlayerRecord *record, ObjectPosition *position, struct SpriteFrameState *sprite);
void install_actor_interaction_handler(struct TownPlayerRecord *record);
#endif
