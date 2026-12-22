#ifndef TOWN_PERSON_STATE_H
#define TOWN_PERSON_STATE_H
struct SpriteFrameState;
/* Prototypes of the functions defined in src/town/person/state/. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

struct TownObjectRecord;
struct ReactionState;
struct SpriteFrameState;

/* initialize_two_value_adjustment_action.c */
void drift_act_jorda_until_expiry(TownObjectRecord *object, ObjectPosition *position);

/* step_heading_turn_sequence.c */
void step_heading_turn_sequence(TownObjectRecord *sequence);

/* drift_act_nico_until_expiry.c */
void drift_act_nico_until_expiry(TownObjectRecord *object, ObjectPosition *position);

/* run_handler_and_enter_state_four.c */
void run_handler_and_enter_state_four(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* set_flag_object_heading_zero.c */
void set_flag_object_heading_zero(TownObjectRecord *object);

/* clear_record_indexed_flag.c */
#include "town/person/state_updates.h"

/* dispatch_status_triggered_handler.c */
void dispatch_status_triggered_handler(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* dispatch_status_triggered_update.c */

/* forward_flag_state_update.c */
void forward_flag_state_update(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* increment_flag_object_counter.c */
void increment_flag_object_counter(TownObjectRecord *object);

/* initialize_actor_clear_shared_flag.c */
void initialize_actor_clear_shared_flag(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* initialize_actor_clear_table_flag.c */
void initialize_actor_clear_table_flag(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* initialize_actor_reaction_and_fixed_state.c */
void initialize_actor_reaction_and_fixed_state(TownObjectRecord *actor, struct ObjectPosition *motion, SpriteFrameState *sprite);

/* initialize_actor_state_table.c */
void initialize_actor_state_table(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

/* initialize_entity_action_state.c */
void initialize_entity_action_state(TownObjectRecord *entity, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* initialize_indexed_callback_state.c */
void initialize_indexed_callback_state(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* initialize_mother_event_object_state.c */
void initialize_mother_event_object_state(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* initialize_object_assigns_state_data.c */

/* initialize_person_state.c */
void initialize_person_state(TownObjectRecord *object, ObjectPosition *position);

/* initialize_reaction_object_and_clear_flag.c */
void initialize_reaction_object_and_clear_flag(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* install_object_handler_and_clear_slot_flag.c */
void install_object_handler_and_clear_slot_flag(TownObjectRecord *object);

/* install_update_after_flag_clear.c */
void install_update_after_flag_clear(struct TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* invoke_flag_state_callback.c */
void invoke_flag_state_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* invoke_state_indexed_callback.c */
void invoke_state_indexed_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* process_object_flag_bits.c */
void reset_object_entries_on_flag_bits(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* reset_indexed_flag_install_handlers.c */
void reset_indexed_flag_install_handlers(TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* reset_menu_state.c */
void reset_menu_state(TownObjectRecord *menu, ObjectPosition *position, SpriteFrameState *sprite);

/* reset_mother_event_global_state.c */
void reset_mother_event_global_state(TownObjectRecord *object);

/* reset_object_flag_and_set_countdown.c */
void reset_person_slot_flag_and_angle(TownObjectRecord *object);

/* initialize_scene_slot_39.c */
void initialize_scene_slot_39(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);

/* reset_reaction_global_flag_and_angle.c */
void reset_reaction_global_flag_and_angle(TownObjectRecord *object);

/* run_object_handlers_supplied_state.c */
void run_object_handlers_supplied_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* set_actor_flag_copy_global.c */
void set_actor_flag_copy_global(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite);

/* set_flag_object_direction_c.c */
void set_flag_object_heading_three_quarter_turn(TownObjectRecord *object);

/* set_person_status_and_code.c */
void set_person_status_and_code(TownObjectRecord *object, struct SceneCollider *collider);

/* switch_actor_state.c */
void switch_actor_state(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* tick_counter_and_enter_state_three.c */
void tick_counter_and_enter_state_three(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite, s32 check_arg);

/* update_object_state_and_lookup.c */
void update_object_state_and_lookup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* update_person_global_state.c */
void update_person_global_state(TownObjectRecord *object, s32 call_arg, ObjectPosition *position);

void step_heading_turn_sequence_reversed(TownObjectRecord *sequence);

void D_800CDA6C(struct TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern s32 flag_bits_reset_heading_entries[];
extern s32 update_after_flag_clear_heading_entries[];
extern s32 actor_state_switch_heading_entries[];
extern s32 mother_event_object_state_heading_entries[];
extern s32 *town_slot_2_animation_tables[];
extern PersonDescriptor town_slot_2_descriptor[];
extern TownStateHandler town_slot_2_state_handlers[];
extern TownIndexedHandler town_slot_2_indexed_handlers[];
extern s32 reaction_object_heading_entries[];
extern s32 entity_action_state_heading_entries[];
extern u16 town_saved_motion_heading;

extern s8 D_80082710;
void D_800CBFAC(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern TownIndexedHandler person_flag_state_callbacks[];
extern TownIndexedHandler person_state_callbacks[];

/* initialize_actor_reaction_and_fixed_state at 0x800CDFF8. */
void func_800CDFF8(TownObjectRecord *actor, struct ObjectPosition *state, SpriteFrameState *output);

#endif
