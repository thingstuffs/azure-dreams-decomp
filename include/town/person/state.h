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

/* drift_act_jorda_until_expiry.c */
void drift_act_jorda_until_expiry(TownObjectRecord *object, ObjectPosition *position);

/* step_heading_turn_sequence.c */
void step_heading_turn_sequence(TownObjectRecord *sequence);

/* drift_act_nico_until_expiry.c */
void drift_act_nico_until_expiry(TownObjectRecord *object, ObjectPosition *position);

/* run_handler_and_enter_state_four.c */
void run_handler_and_enter_state_four(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* set_flag_object_heading_zero.c */
void set_flag_object_heading_zero(TownObjectRecord *object);

#include "town/person/state_updates.h"

/* restore_handler_when_animation_done.c */
void restore_handler_when_animation_done(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* apply_object_setup_update_d.c */
void apply_object_setup_update_d(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* increment_flag_object_counter.c */
void increment_flag_object_counter(TownObjectRecord *object);

/* start_timed_actor_animation.c */
void start_timed_actor_animation(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* start_two_part_person_animation.c */
void start_two_part_person_animation(TownObjectRecord *actor, ObjectPosition *unused_position,
                                     SpriteFrameState *sprite);

/* start_actor_reaction_jump.c */
void start_actor_reaction_jump(TownObjectRecord *actor, struct ObjectPosition *position, SpriteFrameState *sprite);

/* start_one_shot_person_animation.c */
void start_one_shot_person_animation(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

/* start_attached_variant_countdown.c */
void start_attached_variant_countdown(TownObjectRecord *entity, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite);

/* initialize_indexed_callback_state.c */
void init_indexed_callback_state(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* initialize_mother_event_object_state.c */
void init_mother_event_object_state(TownObjectRecord *object, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite);

/* init_kewne_follower.c */
void init_kewne_follower(TownObjectRecord *object, ObjectPosition *position);

/* initialize_reaction_object_and_clear_flag.c */
void init_reaction_and_clear_nico_motion(TownObjectRecord *object, ObjectPosition *unused_position,
                                         SpriteFrameState *sprite);

/* install_object_handler_and_clear_slot_flag.c */
void install_object_handler_and_clear_slot_flag(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                                struct SpriteFrameState *unused_sprite);

/* start_person_move_and_schedule_table_switch.c */
void start_person_move_and_schedule_table_switch(struct TownObjectRecord *object, ObjectPosition *position,
                                                 SpriteFrameState *sprite);

/* invoke_flag_state_callback.c */
void invoke_flag_state_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* play_follow_up_animation_when_done.c */
void play_follow_up_animation_when_done(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* install_flipped_actor_tables_on_anim_done.c */
void install_flipped_actor_tables_on_anim_done(TownObjectRecord *object, struct ObjectPosition *position,
                                               struct SpriteFrameState *sprite);

/* restore_cherrl_tables_after_animation.c */
void restore_cherrl_tables_after_animation(TownObjectRecord *object, ObjectPosition *position,
                                           SpriteFrameState *sprite);

/* reset_mother_event_global_state.c */
void reset_mother_event_global_state(TownObjectRecord *object);

/* reset_person_slot_flag_and_angle.c */
void reset_person_slot_flag_and_angle(TownObjectRecord *object);

/* init_mee_person.c */
void init_mee_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);

/* clear_nico_motion_and_set_origin_heading.c */
void clear_nico_motion_and_set_origin_heading(TownObjectRecord *object);

/* create_timed_effect_and_move_to_target.c */
void create_timed_effect_and_move_to_target(TownObjectRecord *object, ObjectPosition *position,
                                            SpriteFrameState *sprite);

/* init_kewne_person.c */
void init_kewne_person(TownObjectRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite);

/* set_flag_object_heading_three_quarter_turn.c */
void set_flag_object_heading_three_quarter_turn(TownObjectRecord *object);

/* start_person_color_flash.c */
void start_person_color_flash(TownObjectRecord *object, struct SceneCollider *collider);

/* start_short_animation_on_timeout.c */
void start_short_animation_on_timeout(TownObjectRecord *actor, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite);

/* tick_counter_and_enter_state_three.c */
void tick_counter_and_enter_state_three(TownObjectRecord *object, ObjectPosition *position,
                                        struct SpriteFrameState *sprite, s32 unused_arg);

/* turn_person_toward_face_or_player.c */
void turn_person_toward_face_or_player(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* restore_person_heading_and_position.c */
void restore_person_heading_and_position(TownObjectRecord *object, TownObjectRecord *same_object,
                                         ObjectPosition *position);

void step_heading_turn_sequence_reversed(TownObjectRecord *sequence);

extern TownAnimationSource flag_bits_reset_heading_entries[];
extern TownAnimationSource update_after_flag_clear_heading_entries[];
extern TownAnimationSource actor_state_switch_heading_entries[];
extern TownAnimationSource mother_event_object_state_heading_entries[];
extern TownAnimationSource *town_slot_2_animation_tables[];
extern PersonDescriptor town_slot_2_descriptor[];
extern TownStateHandler town_slot_2_state_handlers[];
extern TownIndexedHandler town_slot_2_indexed_handlers[];
extern TownAnimationSource reaction_object_heading_entries[];
extern TownAnimationSource entity_action_state_heading_entries[];
extern u16 town_saved_motion_heading;

/* The motion_id of one person's slot in object_index_slots; as with reacting_person_motion_id, every copy of
 * start_timed_actor_animation clears the slot of its own person (here person 22). */
extern s8 animated_person_motion_id;

void invoke_state_indexed_callback(TownObjectRecord *, ObjectPosition *, SpriteFrameState *);
extern TownIndexedHandler person_flag_state_callbacks[];
extern TownIndexedHandler person_state_callbacks[];

/* Linked copy of start_actor_reaction_jump. */
void start_person_spinning_jump(TownObjectRecord *actor, struct ObjectPosition *position, SpriteFrameState *sprite);

#endif
