#ifndef DUNGEON_ACTOR_H
#define DUNGEON_ACTOR_H
#include "shared/sprite_part_command.h"
#include "dungeon/actor/salam_particles.h"
struct ActorRecord;
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"
struct SpriteFrameState;
struct FallingParticleImpactBody;

void reserve_tw_mon_load(s32 request);

void jyotyu_set_reserve_all(void);
void jyotyu_set_reserve_dngn(void);
void announce_familiar_defeat(ActorRecord *actor);
void fade_out_and_remove_actor(ActorRecord *actor_data, s32 unused, SpriteFrameState *visual,
                               ActorRecord *current_actor);
void begin_player_wait(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                       ActorRecord *actor);
s16 begin_player_frog_attack(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor);
s16 has_familiar_with_combined_action(void);
s16 check_enabled_neighbor_height(s32 world_x, s32 world_y, s16 world_z, u32 direction, struct ActorRecord *target);
s16 check_actor_targetable(ActorRecord *actor);
s32 check_row_column_or_diagonal_alignment(SpriteFrameState *source_sprite, SpriteFrameState *target_sprite);
s32 check_tile_path_clear(ActorRecord *source, ActorRecord *target);
s32 choose_target_and_attack_or_step(ActorRecord *actor_arg, ObjectPosition *position, SpriteFrameState *sprite);
void copy_species_name_to_actor(ActorRecord *actor);
ActorRecord *find_next_actor_in_room_or_adjacent(s32 x, s32 y, ActorRecord *end, ActorRecord *owner);
void rotate_actor_movement_queue(SpriteFrameState *sprite, ActorRecord *actor);
void begin_player_frog_hit_reaction(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                    ActorRecord *actor);
void update_frog_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern void begin_player_frog_step(PlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite,
                                   ActorRecord *actor);

s32 advance_actor_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 check_actor_floor_trap(SpriteFrameState *sprite, ActorRecord *target);
void update_sleeping_frog(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_actor_fade_out(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          ActorRecord *actor);
void begin_frog_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                            ActorRecord *actor);
void select_floor_entry_under_player(SpriteFrameState *sprite, ActorRecord *actor);
void update_frog_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_wall_of_storm(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_wall_of_ice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

s16 resolve_monster_move_choice(ActorRecord *initial, ObjectPosition *position, SpriteFrameState *sprite,
                                s32 force_move);

s32 roll_actor_attack_loss(ActorRecord *actor, s16 chance);

/* Callback entry points. */
void handle_sleeping_frog_input(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
struct PositionedGraphicEffectBody;
void fade_color_toward_half_and_complete(struct PositionedGraphicEffectBody *effect, s32 unused,
                                         SpriteFrameState *sprite);

/* dungeon/actor/tile_overlap_recovery.c */
s32 try_move_actor_to_valid_position(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                     ActorRecord *actor);

/* dungeon/actor/apply_actor_hp_delta.c */
void apply_actor_hp_delta(ActorRecord *entity);

/* dungeon/actor/apply_pending_actor_level_up.c */
s16 apply_pending_actor_level_up(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
s16 check_scaled_value_threshold(ActorRecord *actor);

s16 try_apply_magic_bind_status(ActorRecord *entity, s16 threshold, s8 duration);

s16 select_dungeon_spawn_tile(u8 *x_out, u8 *y_out);

s16 get_floor_marker_kind_at_tile(s16 tile_x, s16 tile_y);

s32 begin_actor_out_of_mp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
/* Always returns null, clearing the caller's target. The loader itself updates the familiar slot. */
ActorRecord *load_and_replace_actor(SpriteFrameState *unused_sprite, ActorRecord *entity);
#include "dungeon/actor/status.h"
void begin_actor_defeat_with_frames(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *display,
                                    u8 *facing_variants);
void begin_actor_spell_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                              u8 *direction_table, ActorActionHandler next_state);
s32 cap_hp_delta_at_max_hp(ActorRecord *actor);
s16 is_over_floor_gap_without_target(u16 x, u16 y, s32 z, ActorRecord *target);
s32 is_actor_poison_proof(struct ActorRecord *entity);
ActorRecord *choose_nearest_target_actor(SpriteFrameState *sprite, ActorRecord *actor, s32 score_limit);
struct ObjectNodeHeader *create_actor_spell_effect(ActorRecord *actor, ActorAbility *ability, s16 mode,
                                                   u16 *spell_context);
s16 find_actor_slot_by_initial_ability_group(ActorRecord *record);
s32 find_ability_slot_by_status_effect(ActorRecord *actor, u8 status_effect_id);
s32 find_familiar_slot_index(ActorRecord *target);
void update_carried_actor_until_set_down(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                         ActorRecord *actor);
s32 has_paralysis_protection(ActorRecord *entity);
s32 has_sleep_protection(ActorRecord *entity);
s32 has_item_theft_protection(ActorRecord *entity, ActorRecord *unused_actor);
void on_actor_status_updated(ActorRecord *actor);
s32 resolve_actor_floor_trap_once(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor);
s16 get_weapon_spell_id(s32 spell_id);
s16 select_creature_action_and_target(ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor,
                                      s32 notice_range, s16 forget_range, s8 *route_room);
s16 select_highest_level_ability_choice(ActorRecord *actor, u16 element_mask);
s32 update_actor_defeat_removal(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                                ActorRecord *actor);
s32 update_actor_hop_and_grow(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
s32 update_thrown_actor_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);

#include "shared/dungeon_item_entries.h"
s32 choose_usable_ability_or_attack(ActorRecord *actor, ActorRecord *target, u16 *out_angle, s32 prefer_ability);
s32 feed_actor_restore_mp(ActorRecord *actor, s32 mode, DungeonItemEntry *item);
s32 has_brainwash_protection(ActorRecord *entity);
s32 trigger_actor_floor_trap(SpriteFrameState *sprite, ActorRecord *actor);

#include "shared/town_object.h"
void update_wall_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_actor_floor_trap_action(struct SpriteFrameState *unused_sprite, ActorRecord *actor);
void begin_actor_throw_from_attachment(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor);
s32 is_actor_attack_loss_proof(ActorRecord *entity);
#include "shared/catalog_text.h"
void update_wall_of_fire(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);

s32 update_actor_hop_and_shrink(struct ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                struct ActorRecord *actor);

s32 update_monster_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

s32 fade_actor_to_removal(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                          ActorRecord *actor);
void update_volcano_rock_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_wall_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

ObjectNodeHeader *create_four_groups_of_angular_effects(s16 pos_x, s16 pos_y, s16 pos_z, s32 unused);

struct QuadBatch;
s32 transform_linked_quad_batches(struct QuadBatch *initial_batch, ObjectPosition *initial_position,
                                  SpriteFrameState *sprite);

s16 get_clamped_defense_bonus(ActorRecord *entity);

u32 apply_bark_to_actor(ActorRecord *actor, s16 chance, s16 duration);

ObjectNodeHeader *create_six_trailing_effects_for_target(ObjectPosition *origin, ObjectPosition *target_pos,
                                                         ActorRecord *actor, SpriteFrameState *source_sprite);
ObjectNodeHeader *create_linked_graphic_chain(ObjectPosition *source_pos, ActorRecord *owner, s32 sprite_id,
                                              s16 is_fusion_result);

extern struct DungeonParameters angular_effect_ellipse_source;
extern SpritePartCommand angular_effect_sprite_source[];
extern u8 dungeon_actor_returned_to_town_tail_message[36];
extern u8 feed_large_mp_gain_text[];
extern u8 feed_medium_mp_gain_text[];
extern u8 feed_no_mp_gain_text[];
extern u8 feed_period[];
extern u8 feed_refused_anorexia_text[];
extern u8 feed_small_mp_gain_text[];
extern u8 magic_bind_applied_message[37];
extern u8 magic_bind_failed_message[27];
extern u8 familiar_ai_mode_advanced_message[];
extern u8 status_flag_blocked_action_message[];
extern u8 summoned_creature_removed_message[];
extern u8 egg_bomb_monster_removed_message[];
void draw_paired_clipped_sprites(ActorRecord *left_actor, ActorRecord *right_actor);
s32 roll_sleep_effect(ActorRecord *actor, s16 chance, s8 duration);

s32 try_attack_target_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                           ActorRecord *actor_ptr);
s32 update_actor_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void noop_shared_hook(void);

s32 get_ability_slot_range(ActorRecord *actor, s32 slot_index);

/* The prefer_ability argument of choose_usable_ability_or_attack sets the order of attack checks. */
enum TurnActionPreference {
    TURN_PREFER_ATTACK = 0, /* Take a valid adjacent attack immediately before considering spells */
    TURN_PREFER_ABILITY = 1, /* Try spells first and use an adjacent attack if no spell was selected */
};

/* reserve_tw_mon_load stores the next monster resource request in town_resource_request. */
#define TOWN_LOAD_EXTRA_THEN_BASE 2 /* Load the second resource and schedule the first for the next pass */

/* The mode passed to create_actor_spell_effect selects the cost, name and effect tables. */
enum SpellCastMode {
    SPELL_CAST_NORMAL = 0, /* One spell by itself, not a combined one */
    SPELL_CAST_COMBINED = 1, /* Target the player for a joint cast and use the weapon spell tables */
};

/* The second argument of apply_bark_to_actor controls the paralysis roll. */
/* Paralyze when the roll modulo the target’s luck falls below this threshold */
#define ZU_BARK_PARALYSIS_CHANCE_LIMIT 0x10

/* The third argument of apply_bark_to_actor sets the paralysis timer. */
#define ZU_BARK_PARALYSIS_DURATION 16 /* Set the paralysis status timer to this many updates on a successful roll */

#endif
