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
#include "shared/audio_commands.h"
extern u8 *interaction_fallback_entries[];
extern void dispatch_actor_interaction_with_fallback(void);
#include "town/player/interaction_updates.h"
extern u8 *threshold_interaction_entries[];
extern void update_threshold_object_with_interaction(void);
extern void update_actor_movement_with_radial_effects(struct TownPlayerRecord *object_id, ObjectPosition *motion, struct SpriteFrameState *sprite);
void initialize_action_object_type_three(struct TownPlayerRecord *player, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_actor_action_state(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);
void initialize_action_object_type_six(struct TownPlayerRecord *player, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
#include "town/player/action_object.h"
void initialize_movement_actions(struct TownPlayerRecord *player, s32 setup_arg, struct SpriteFrameState *sprite, s32 setup_extra);
void initialize_actor_position_interaction_action(struct TownPlayerRecord *player, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_input_driven_scene_object(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);
#endif
