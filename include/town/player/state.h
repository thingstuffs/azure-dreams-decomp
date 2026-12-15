#ifndef TOWN_PLAYER_STATE_H
#define TOWN_PLAYER_STATE_H

struct SpriteFrameState;
/* Prototypes of the functions defined in src/town/player/state/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/position_views.h"
#include "town/player/record.h"
#include "town/player/state_fields.h"

struct TownRectangle;
struct EntityRec;
struct TownObjectRecord;

/* advance_player_state.c */
void advance_player_state(struct TownObjectRecord *context, ObjectPosition *position, SpriteFrameState *updateData);

/* clear_script_flag_bit.c */
void clear_script_flag_bit(s32 bit_index);

/* clear_shared_flag_and_initialize_object.c */
void clear_shared_flag_and_initialize_object(struct TownPlayerRecord *state, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* sync_collision_motion_y.c */
void sync_collision_motion_y(ObjectPosition *source);

/* play_sound_by_height_range.c */
void play_sound_by_height_range(void);

/* ease_object_value_and_advance_state.c */
void ease_object_value_and_advance_state(TownPlayerRecord *state, ObjectPosition *object);

/* forward_state_value_to_handler_a.c */
void forward_state_value_to_handler_a(TownPlayerRecord *state, ObjectPosition *value);

/* forward_state_value_to_handler_b.c */
void forward_state_value_to_handler_b(TownPlayerRecord *state, ObjectPosition *value);

/* get_script_flag_mask.c */
s32 get_script_flag_mask(s32 flagIndex);

/* initialize_actor_action_state.c */
void initialize_actor_action_state(struct TownPlayerRecord *object, ObjectPosition *state, struct SpriteFrameState *sprite);

/* initialize_actor_interaction_state.c */
void install_actor_interaction_handler(struct TownPlayerRecord *object);

/* initialize_mode_state_tables.c */
void initialize_mode_state_tables(void);

/* initialize_player_slot_state.c */
void initialize_player_slot_state(struct TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_record_and_clear_shared_flag.c */
void initialize_record_and_clear_shared_flag(struct TownPlayerRecord *primary_value, ObjectPosition *secondary_value, struct SpriteFrameState *sprite);

/* initialize_state_from_terminated_entries.c */
void initialize_state_from_terminated_entries(struct TownRectangle **entries);

/* read_script_flag_range.c */
s32 read_script_flag_range(s32 start_index, s32 count);

/* reset_player_slot_state.c */
void reset_player_slot_state(struct TownPlayerRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* run_action_with_flag_fallback.c */

/* run_the_action_sequence_context_unless_flag_a_set.c */
struct ObjectNodeHeader;
struct ObjectNodeHeader *create_item_menu_unless_minigame(struct ObjectNodeHeader **list_head);

/* select_next_item_state.c */
void select_next_item_state(struct TownPlayerRecord *object, ObjectPosition *position, SpriteFrameState *context);

/* set_handler_counter_and_clear_flag.c */
void set_handler_counter_and_clear_flag(struct TownPlayerRecord *state, ObjectPosition *target);

/* set_script_flag_bit.c */
void set_script_flag_bit(s32 bit_index);

/* set_state_bytes_from_flags.c */
void set_state_bytes_from_flags(s32 flags, struct TownObjectRecord *object);

/* stop_scene_player_and_defer_action_setup.c */
void stop_scene_player_and_defer_action_setup(void);

/* update_actor_action_state.c */
void update_actor_action_state(struct TownPlayerRecord *state, ObjectPosition *motion, struct SpriteFrameState *sprite);

/* update_actor_and_dispatch_state.c */
void update_actor_and_dispatch_state(TownPlayerRecord *actor, ObjectPosition *record, struct SpriteFrameState *sprite);

/* update_actor_with_interaction_state.c */
void update_actor_with_interaction_state(struct TownPlayerRecord *controller, ObjectPosition *entity, SpriteFrameState *context);

/* update_entity_and_dispatch_timed_state.c */
void update_entity_and_dispatch_timed_state(struct TownPlayerRecord *state, ObjectPosition *position, struct SpriteFrameState *sprite);

/* write_script_flag_range.c */
void write_script_flag_range(s32 base, s32 bits, s32 count);

void run_action_with_flag_fallback(struct TownPlayerRecord *value, ObjectPosition *context, SpriteFrameState *sprite);


extern u8 *D_800D00F0[2];
extern u8 *D_800D00F8[2];
extern s16 D_800D0454[];

extern s32 town_item_menu_bag_full_message;

void update_state_limits(ObjectPosition *position);

/* get_script_flag_mask at 0x8001E670. */
s32 func_8001E670(s32 flag_index);

/* Linked copy of set_script_flag_bit. */
void func_8001849C(s32);

#endif
