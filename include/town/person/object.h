#ifndef TOWN_PERSON_OBJECT_H
#define TOWN_PERSON_OBJECT_H
struct TownObjectRecord;
/* Prototypes of the functions defined in src/town/person/object/. */

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "shared/vector.h"

struct TownObjectRecord;
struct SpriteFrameState;

/* fall_person_until_landing.c */
void fall_person_until_landing(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* advance_entity_countdown.c */
void update_entity_countdown(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* advance_object_and_run_follow_up.c */
void advance_object_and_run_follow_up(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* Register the sprite if necessary, clear the slot's motion ID and reset the person's animation and script handler. */
void register_object_and_apply_setup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* Restore the second set of direction animations, install the script motion handler and clear the slot's active
 * flag. */
void reset_person_animation_and_script_handler(TownObjectRecord *object, ObjectPosition *position,
                                               SpriteFrameState *sprite);

/* init_person_target_move.c */
void init_person_target_move(struct TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* set_person_descriptor_tables.c */
void set_person_descriptor_tables(struct TownObjectRecord *object);

/* set_mia_data_tables.c */
void set_mia_data_tables(struct TownObjectRecord *object);

/* call_object_callback.c */
void call_object_callback(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* The same routine under the name the resident message code compares with. */
void person_motion_tag(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* is_person_selected_for_player_action.c */
s32 is_person_selected_for_player_action(TownObjectRecord *other);

/* clear_object_slot_and_mark_removed.c */
void clear_object_slot_and_mark_removed(TownObjectRecord *object);

/* update_then_remove_town_object.c */
void update_then_remove_town_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* create_kewne_follower.c */
void create_kewne_follower(void);

/* retire_person_or_run_state_callback.c */
void retire_person_or_run_state_callback(struct TownObjectRecord *object, ObjectPosition *position,
                                         struct SpriteFrameState *sprite);

/* forward_object_setup_arguments.c */
void forward_object_setup_arguments(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* forward_to_select_setup_path.c */
void forward_to_select_setup_path(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite,
                                  s32 value_3);

/* update_reaction_vertical_ease.c */
void update_reaction_vertical_ease(TownObjectRecord *object);

/* initialize_mother_event_object.c */
void init_mother_event_object(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* load_entries_and_advance_state.c */
void set_direction_animations_and_advance_phase(TownObjectRecord *object, ObjectPosition *unused_position,
                                                struct SpriteFrameState *sprite);

/* initialize_orbiting_object.c */
void init_orbiting_object(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* register_object_slot_with_tables.c */
/* Install the generic person handlers, store the four per-person data tables
 * (+0x58, +0x5C, +0x7C and the descriptor at +0x80) and register the object in
 * object_index_slots[slot]. */
void func_800C3050(struct TownObjectRecord *object, s32 slot_index, TownStateHandler *state_handlers,
                   TownIndexedHandler *indexed_handlers, TownAnimationSource **animation_tables,
                   PersonDescriptor *descriptor);
void register_object_slot_with_tables(struct TownObjectRecord *object, s32 person_id, TownStateHandler *state_handlers,
                                      TownIndexedHandler *indexed_handlers, TownAnimationSource **animation_tables,
                                      PersonDescriptor *descriptor);

/* reset_heading_and_update_object.c */
void reset_heading_and_update_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* start_person_jump.c */
void start_person_jump(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

/* init_mia_person.c */
void init_mia_person(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

/* initialize_actor_response_object.c */
void init_actor_response_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* start_random_wait_select_setup.c */
void start_random_wait_select_setup(struct TownObjectRecord *object, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite);

/* initialize_bounce_reaction_object.c */
void init_bounce_reaction_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* initialize_object_handlers.c */
void init_object_handlers(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite);

/* use_patty_sprite_animations.c */
void use_patty_sprite_animations(struct TownObjectRecord *object, ObjectPosition *unused_position,
                                 struct SpriteFrameState *unused_sprite);

/* flight_and_camera.c */
void init_angel_person(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void set_camera_chase_data(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite);
void clear_slot_flag_and_update(struct TownObjectRecord *obj, struct ObjectPosition *position,
                                struct SpriteFrameState *sprite);
void accelerate_to_lower_limit(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);
void init_actor_handler_state(struct TownObjectRecord *actor, ObjectPosition *motion);
void *create_gray_sprite_following_owner(struct ObjectNodeHeader *owner);

/* init_chappie_town_item.c */
void init_chappie_town_item(struct TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* initialize_object_tables.c */
void init_object_tables(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* init_reaction_object_with_z_velocity.c */
void init_reaction_object_with_z_velocity(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

#include "town/person/state_updates.h"

/* init_reaction_object_with_timer.c */
void init_reaction_object_with_timer(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* init_roam_range_and_collider.c */
void init_roam_range_and_collider(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *unused_sprite);

/* is_default_object_data.c */
s32 is_default_object_data(TownObjectRecord *object);

/* remove_selected_person_on_script.c */
void remove_selected_person_on_script(TownObjectRecord *object);

/* remove_person_when_script_idle.c */
void remove_person_when_script_idle(struct TownObjectRecord *object);

/* reset_matching_transform_object.c */
void reset_matching_transform_object(TownObjectRecord *object);

/* reset_object_handler_after_update.c */
void reset_object_handler_after_update(TownObjectRecord *object, ObjectPosition *unused_position,
                                       SpriteFrameState *sprite);

/* restart_person_countdown_update.c */
void restart_person_countdown_update(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                     SpriteFrameState *sprite);

/* start_person_jump_countdown.c */
void start_person_jump_countdown(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                 SpriteFrameState *sprite);

/* reset_person_heading_half_turn.c */
void reset_person_heading_half_turn(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                    SpriteFrameState *sprite);

/* reset_person_heading_quarter_turn.c */
void reset_person_heading_quarter_turn(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                       SpriteFrameState *sprite);

/* start_timed_person_animation.c */
void start_timed_person_animation(struct TownObjectRecord *object, ObjectPosition *unused_position,
                                  SpriteFrameState *sprite);

/* clear_actor_status_and_restore_stats.c */
void clear_actor_status_and_restore_stats(ActorRecord *actor);

/* run_object_state_and_facing_sprite.c */
void run_object_state_and_facing_sprite(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* select_object_setup_path.c */
s32 select_object_setup_path(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* use_fur_sprite_animations.c */
void use_fur_sprite_animations(TownObjectRecord *object, ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite);

/* restore_collider_mode_when_not_current.c */
void restore_collider_mode_when_not_current(TownObjectRecord *object);

/* store_person_in_slot_and_reset.c */
void store_person_in_slot_and_reset(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* update_entity_countdown_completion.c */
void spawn_attached_variant_on_timeout(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);

/* update_object_orbit_and_timer.c */
void update_object_orbit_and_timer(struct TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* update_person_object.c */
void update_person_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* remove_current_person_on_script.c */
void remove_current_person_on_script(TownObjectRecord *object, ObjectPosition *unused_position,
                                     SpriteFrameState *unused_sprite);

/* Shared person animation, positioning, countdown and effect routines and their data. */
void set_direction_animations(TownObjectRecord *object, SpriteFrameState *sprite, TownAnimationSource *entries);

void interpolate_person_to_saved_position(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void unregister_and_update_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

void start_person_scale_animation(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite);

extern TownAnimationSource countdown_expiry_entry_group[];

void add_following_sprite_on_timeout(TownObjectRecord *object, ObjectPosition *position,
                                     struct SpriteFrameState *sprite);

void start_owner_dumpling_spawn_countdown(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                          struct SpriteFrameState *sprite);

extern TownAnimationSource effect_spawn_countdown_entries[];

void start_effect_spawn_countdown(TownObjectRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite);

extern TownAnimationSource entity_countdown_entries[];

void update_counter_and_start_entity_countdown(TownObjectRecord *object, ObjectPosition *position,
                                               SpriteFrameState *sprite);

extern SpriteSourceEntry common_object_sprite_sources[];

extern PersonDescriptor mia_descriptor;
extern TownIndexedHandler mia_script_action_handlers[];

void create_chappie_town_item(ObjectPosition *position);

/* Linked copy of init_orbiting_object. */
void func_800CDE4C(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* Linked copies of start_random_wait_select_setup. */
void start_random_wait_before_spinning_jump(struct TownObjectRecord *, struct ObjectPosition *,
                                            struct SpriteFrameState *);
void func_800CDE9C(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* Linked copies of start_person_jump. */
void start_person_counted_jump(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);
void start_person_counted_jump_b(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* Linked copies of set_person_descriptor_tables. */
void assign_object_data_pointers(struct TownObjectRecord *);
void func_800CB73C(struct TownObjectRecord *);

#endif
