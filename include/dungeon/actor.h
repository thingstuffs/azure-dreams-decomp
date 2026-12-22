#ifndef DUNGEON_ACTOR_H
#define DUNGEON_ACTOR_H
#include "dungeon/actor/salam_particles.h"
struct ActorRecord;
#include "common.h"
#include "shared/object_node.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"
struct SpriteFrameState;
struct FallingParticleImpactBody;
void randomize_color(struct FallingParticleImpactBody *action, ObjectPosition *unused_position, SpriteFrameState *sprite);

void reserve_tw_mon_load(s32 request);

void jyotyu_set_reserve_all(void);
void jyotyu_set_reserve_dngn(void);
void actor_motion_resume_address(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void announce_familiar_defeat(ActorRecord *actor);
void fade_out_and_remove_actor(ActorRecord *actor_data, s32 unused, SpriteFrameState *visual, ActorRecord *current_actor);
void begin_action_33_and_dispatch(ActorRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *target);
s32 begin_actor_attack(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);
s32 check_active_object_state_567(void);
s32 check_enabled_neighbor_height(s32 world_x, s32 world_y, s16 world_z, u32 direction, s32 disabled);
s16 check_entity_eligibility(ActorRecord *actor);
s32 check_row_column_or_diagonal_alignment(SpriteFrameState *source_sprite, SpriteFrameState *target_sprite);
s32 check_tile_path_clear(ActorRecord *source, ActorRecord *target);
s32 choose_best_eligible_entry_for_actor(ActorRecord *actor_arg, s32 action_arg, SpriteFrameState *sprite);
void copy_species_name_to_actor(ActorRecord *entity);
ActorRecord *find_eligible_nearby_entry(s32 x, s32 y, ActorRecord *end, ActorRecord *owner);
void rotate_actor_movement_queue(SpriteFrameState *sprite, ActorRecord *actor);
void run_saved_actor_action(ActorRecord *object, ObjectPosition *unused_position, SpriteFrameState *animation, ActorRecord *actor);
void update_actor_facing_animation(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
extern void update_actor_movement_and_map_flags(PlayerRecord *player, ObjectPosition *position,struct SpriteFrameState *sprite, ActorRecord *actor);

s32 advance_actor_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *visual, ActorRecord *actor);
s16 check_actor_floor_trap(SpriteFrameState *sprite, ActorRecord *target);
void advance_actor_action_controller(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_actor_flagged_action(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *stats_actor);
void initialize_actor_direction_table(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);
void select_position_data_and_update_owner(SpriteFrameState *sprite, ActorRecord *actor);
void update_actor_landing(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor);



void dispatch_actor_actions_and_integrate_gravity(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite);
void update_actor_gravity(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite);

s16 resolve_monster_move_choice(ActorRecord *initial, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);


s32 roll_actor_stack_split(ActorRecord *actor, s32 chance);

/* Callback entry points. */
void apply_pending_actor_updates(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
struct PositionedGraphicEffectBody;
void fade_color_toward_half_and_complete(struct PositionedGraphicEffectBody *effect, s32 unused, SpriteFrameState *sprite);

/* dungeon/actor/movement_overlap_wait_g00334.c */
s32 try_move_actor_to_valid_position(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);

/* dungeon/actor/apply_clamped_actor_value_delta.c */
void apply_clamped_actor_value_delta(ActorRecord *entity);

/* dungeon/actor/process_selected_actor_record.c */
s16 process_selected_actor_record(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 check_scaled_value_threshold(ActorRecord *actor);


s32 attempt_action_six_if_eligible(ActorRecord *entity, s16 threshold, s8 action_arg);

/* Functions and data declared for other files. */
s16 select_dungeon_spawn_tile(u8 *x_out, u8 *y_out);

s16 lookup_definition_pair_value(s16 firstKey, s16 secondKey);

s32 advance_actor_pending_action(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
ActorRecord *advance_staged_entity_load(SpriteFrameState *unused_sprite, ActorRecord *entity); /* every path returns null; callers store it as the replacement actor */
#include "dungeon/actor/status.h"
void begin_actor_display_action(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *display, u8 *facing_variants);
void begin_actor_spell_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_table, ActorActionHandler next_state);
s32 cap_pending_actor_value_delta(ActorRecord *actor);
s16 check_adjacent_tile_height_clearance(u16 x, u16 y, s32 z, ActorRecord *target);
s32 check_entity_flag_20000000(struct ActorRecord *entity);
ActorRecord *choose_best_eligible_entry(SpriteFrameState *sprite, ActorRecord *actor, s32 score_limit);
void *create_actor_spell_effect(void *actor, void *record_data, s16 mode, void *action_flags);
s16 find_matching_initial_stat_slot(u8 *record);
s32 find_slot_by_definition_kind(ActorRecord *actor, u8 kind);
s32 find_familiar_slot_index(ActorRecord *target);
void finish_actor_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s32 has_paralysis_protection(ActorRecord *entity);
s32 has_sleep_protection(ActorRecord *entity);
s32 has_item_theft_protection(ActorRecord *entity, ActorRecord *unused_actor);
void on_actor_status_updated(ActorRecord *actor);
s32 resolve_actor_floor_trap_once(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 resolve_alternate_spell_id(s32 tile_index);
s32 select_creature_action_and_target(ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *creature, s32 lower_limit, u16 upper_limit, s8 *status_out_addr);
s16 select_highest_value_item(s32 records_addr, s32 item_kind);
s32 update_actor_defeat_removal(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *entity_data);
s32 update_actor_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
s32 update_thrown_actor_travel(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

#include "shared/dungeon_item_entries.h"
struct Ctx;
s32 choose_usable_ability_or_attack(ActorRecord *actor, ActorRecord *target, u16 *out_angle, s32 prefer_ability);
s32 feed_actor_restore_mp(ActorRecord *actor, s32 mode, DungeonItemEntry *item);
s32 has_brainwash_protection(ActorRecord *entity);
s32 trigger_actor_floor_trap(SpriteFrameState *sprite, ActorRecord *actor);

#include "shared/town_object.h"
void advance_actor_status_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_actor_floor_trap_action(struct SpriteFrameState *unused_sprite, ActorRecord *actor);
void begin_actor_throw_from_attachment(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
s32 check_entity_flag_4000(ActorRecord *entity);
#include "shared/catalog_text.h"
void update_actor_floor_contact(ActorRecord *actor, ObjectPosition *motion_arg, SpriteFrameState *sprite);

s32 update_actor_hop_and_shrink(struct ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, struct ActorRecord *actor);


s32 forward_actor_defeat_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s32 forward_actor_defeat_removal_second(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity_data);

s32 fade_actor_to_removal(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *visual, ActorRecord *entity);
void initialize_actor_action_data(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void fade_counted_actor_to_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void *create_four_groups_of_angular_effects(s16 pos_x, s16 pos_y, s16 pos_z, s32 unused);

struct QuadBatch;
s32 transform_linked_quad_batches(struct QuadBatch *initial_batch, ObjectPosition *initial_position, SpriteFrameState *sprite);

s16 get_shield_defense_bonus(ActorRecord *entity);

u32 advance_eligible_actor_or_perform_action(ActorRecord *actor, s16 action_arg_1, s16 action_arg_2);

void *create_six_trailing_effects_for_target(ObjectPosition *origin, ObjectPosition *target_pos, ActorRecord *actor, SpriteFrameState *source_sprite);
void *create_linked_graphic_chain(ObjectPosition *source_pos, ActorRecord *owner, s32 sprite_id, s16 effect_option);

extern u8 angular_effect_ellipse_source[9];
extern u8 angular_effect_sprite_source[9];
extern u8 dungeon_actor_returned_to_town_tail_message[36];
extern u8 feed_large_mp_gain_text[];
extern u8 feed_medium_mp_gain_text[];
extern u8 feed_no_mp_gain_text[];
extern u8 feed_period[];
extern u8 feed_refused_anorexia_text[];
extern u8 feed_small_mp_gain_text[];
extern u8 magic_bind_applied_message[37];
extern u8 magic_bind_failed_message[27];
extern u8 party_stage_advanced_message[];
extern u8 status_flag_blocked_action_message[];
extern u8 summoned_creature_removed_message[];
extern u8 egg_bomb_monster_removed_message[];
void draw_paired_clipped_sprites(ActorRecord *left_actor, ActorRecord *right_actor);
s32 roll_sleep_effect(ActorRecord *actor, s16 chance, s8 action);

void D_800260DC(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

s32 try_attack_target_tile(ActorRecord *body, void *action_context, SpriteFrameState *sprite, ActorRecord *actor_ptr);
s32 update_spinning_actor_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void no_op_hook_third(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

s32 get_action_slot_range(ActorRecord *actor, s32 entry_index);

#endif
