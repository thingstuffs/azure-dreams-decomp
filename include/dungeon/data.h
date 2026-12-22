#ifndef DUNGEON_DATA_H
#define DUNGEON_DATA_H
#include "dungeon/monster/garuda_frames.h"
#include "shared/vector.h"
#include "dungeon/monster/picket_frames.h"
#include "dungeon/monster/pulunpa_frames.h"
#include "dungeon/globals.h"
#include "dungeon/monster/stealth_frames.h"
#include "dungeon/monster/viper_frames.h"
#include "dungeon/monster/u_boat_frames.h"
#include "dungeon/monster/weadog_frames.h"
#include "dungeon/monster/baloon_frames.h"
/* Data declarations for this image. */

#include "common.h"
#include "shared/game_state.h"
#include "m2c_compat.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_particle_template.h"
#include "shared/dungeon_trail_views.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"
#include "shared/entity_action_selectors.h"
#include "shared/sprite_source.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/sprite_source.h"
#include "shared/object_node.h"

struct CallbackEntry;
struct DungeonParameters;
struct S_800B50B0_Entity;


/* Data declarations. */
extern struct DungeonParameters dungeon_ellipse_parameters;
extern u8 manoeva_frame_set[ ];

/* Functions and data declared for other files. */

extern u8 familiar_call_text[ ];
extern u8 genus_change_text[ ];
extern u8 *item_type_text_prefixes[ ];
extern u8 *item_type_text_suffixes[ ];

extern u8 confusion_cure_text[ ];
extern u16 magic_ball_delay[ ];
extern u8 monster_module_read_descriptor[ ];
extern u8 poison_cure_text[ 25 ];

extern s16 bounded_runtime_counter;
extern u8 fullwidth_period[ ];
extern s32 item_panel_display_ids;
extern s32 saved_random_seed[ ];

extern u8 *dungeon_menu_text_entries[ ];
extern u8 dungeon_palette_row_sources[ ];
extern u8 numeric_character_flags[ ];
extern u8 packed_tile_heights[ ];

extern u16 dungeon_status_flags_alias;

extern u8 battle_message_buffers[ ];

s32 child_particle_draw_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern SpriteSourceEntry countdown_sprite_entries[];
extern SpriteSourceEntry directional_effect_entries[];
extern s16 linked_effect_chain_count[ 6 ];
extern s16 parent_effect_update_flag;
extern u8 particle_fade_pixels[ ];
extern SpriteSourceEntry spark_sprite_entries[];
extern s32 tile_actor_sprite_entries;

extern u8 actor_attack_frames[ ];
extern s16 camera_depth_target[ 5 ];
extern u8 camera_height_tracking[ ];
extern u16 effect_saved_position[ ];
extern u8 familiar_defeat_text[ ];
extern u8 familiar_save_alt_frames[ ];
extern u8 familiar_save_frames[ ];
extern u8 familiar_save_restore_frames[ ];
extern MovingHeight particle_target_height[];
extern u8 pending_player_damage_kind;
extern u8 player_attack_frames[ ];
extern u8 player_attack_start_frames[ ];

extern s16 linked_effect_chain_updated[ 6 ];
extern SpritePartCommand screen_effect_sprite_entries[];
extern u8 screen_transition_pixels[ ];

void paired_random_effect_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern SpriteColor radial_effect_colors; /* the first colour of the radial effect */
extern u8 radial_effect_frames[];
extern u8 ring_effect_work[ ];

extern s16 point_cloud_update_flag[ 5 ];

extern u8 shaded_quad_frame_set[ 9 ];

extern SpriteSourceEntry random_motion_sprite_data_a[ ];
extern SpriteSourceEntry random_motion_sprite_data_b[ ];
extern SpriteSourceEntry random_motion_sprite_data_c[ ];

extern M2C_UNK familiar_menu_action_data;
extern u8 familiar_removed_during_change;
extern u8 player_damage_frames[ ];
extern u8 player_height_step_frames[ ];
extern u8 player_hop_frames[ ];
extern u32 player_idle_turn_count;
extern u8 player_jump_frame_set[ 8 ];
extern u8 player_landing_frame_set[ ];
extern u8 player_push_frames[ ];
extern u8 player_push_loop_frames[ ];
extern u8 player_push_start_frames[ ];
extern u8 player_sleep_frames;
extern u8 player_throw_followup_frames[ 8 ];
extern s32 player_turn_fraction;
extern u8 return_magic_frames[ ];
extern s32 selected_item_action_alias;

extern u16 actor_direction_dispatch_key;
extern s16 beldo_camera_position[ 4 ];
extern struct CameraRotationTarget beldo_camera_rotation;
#include "dungeon/monster/beldo_large_frames.h"
extern s16 beldo_script_timer;
extern u8 encounter_transition_pool_script[ ];

extern u8 ghosh_motion_path[ ];
extern u8 kid_effect_load_done;
extern u32 kid_image_commands;
extern u8 kid_image_load_done;
#include "dungeon/monster/kraken_frames.h"
extern u8 nyuel_effect_load_done[ ];
extern u32 nyuel_image_commands;
extern u8 nyuel_image_load_done[ ];
extern u8 picket_frame_set_8[ ];
extern MonsterInitialStats species_base_stats[];
extern char stack_split_text[ ];
extern u8 status_name_separator[ 12 ];
extern u8 unicorn_effect_load_done[ ];
extern u8 unicorn_image_load_done[ ];

extern u8 baloon_fall_frames[ 8 ];
#include "dungeon/monster/barong_frames.h"

#include "dungeon/monster/beldo_frames.h"
void child_object_update_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 child_texture_entries[ ];
extern u8 death_frame_set_4[ 8 ];
extern u8 death_frame_set_5[ 8 ];
extern u8 death_frame_set_6[ 8 ];
#include "dungeon/monster/ghosh_frames.h"

extern u8 hikewne_frame_set_14[ ];
extern u8 hikewne_frame_set_15[ ];
extern u8 metal_frame_set_2[ ];
extern u8 metal_movement_frames[ ];
extern u8 naplass_frame_set_2[ ];
extern u8 naplass_frame_set_3[ ];
extern u8 picket_frame_set_2[ ];
#include "dungeon/monster/saber_frames.h"

extern u8 ashra_frame_set_1[ ];
extern u8 ashra_frame_set_2[ ];


extern s32 beldo_old_transition_flags[ 3 ];
extern u8 garuda_walk_text[ 16 ];
extern u8 golem_frame_set_2[];
extern u8 golem_frame_set_4[ 8 ];
#include "dungeon/monster/troll_frames.h"


extern SpritePartCommand uboat_aura_sprite_data[];

extern u8 griffon_frame_set_9[ ];
void griffon_slot_c_action_callback(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 grineut_frame_set_10[ ];
extern u8 grineut_frame_set_12[ ];
extern u8 grineut_frame_set_9[ ];
void grineut_slot_c_action_callback(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void grineut_slot_d_action_callback(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void grineut_slot_f_action_callback(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 hikewne_frame_set_16[ ];
extern u8 hikewne_frame_set_17[ ];
extern u8 kewne_frame_set_4[ ];
extern u32 kewne_palette_colors[ ];
extern u8 kewne_turn_frames[ ];
extern u8 kraken_action_handlers[ ];
extern u8 metal_frame_set_1[ ];
#include "dungeon/monster/nyuel_frames.h"
extern s32 picket_slot_f_item_result[ ];

extern u8 ashra_frame_set_3[ ];
extern u8 tyrant_frame_set_1[ ];
extern u8 unicorn_frame_set_1[ ];

struct TownObjectRecord;
struct MovingCollider;
void actor_surface_callback_address(struct TownObjectRecord *actor, struct MovingCollider *subject, struct ObjectPosition *motion, struct SpriteFrameState *context);
s32 linked_object_draw_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 player_move_frames[ ];

/* Effect-bank data that no C file defines. */
/* Sprite source table in the effect bank's data at 0x80025AF0; its allocation
 * extent is not established. */
extern SpriteSourceEntry random_variant_sprite_entries[];
/* Sprite source address in the effect bank's data at 0x80025DF8; element layout
 * and allocation extent are unknown. */
extern SpritePartCommand tinted_sprite_entries[];

/* Dungeon data that no C file defines. */
/* Direction-indexed signed x/y steps at 0x800E2468. */
typedef SignedPair16 ActorDirectionStep;

extern ActorDirectionStep actor_direction_step_pairs[];

/* Eight signed x/y steps at 0x8017610C, selected by the glacier actor's facing (the same direction-step record). */

extern ActorDirectionStep glacier_direction_offsets[];

/* Eight-byte species record: growth rates followed by action flags. */
typedef struct SpeciesGrowthEntry {
    u8 growth[7];
    u8 flags;
} SpeciesGrowthEntry;

extern SpeciesGrowthEntry species_growth_table[];

/* Disc-backed text allocations. */
extern const u32 is_psyched_up_message_slot_a[8];
extern const u32 is_psyched_up_message_slot_b[8];
extern const u32 is_psyched_up_message_slot_c[8];
extern const u32 is_psyched_up_message_slot_d[8];
extern const u32 is_psyched_up_message_slot_e[8];
extern const u32 is_psyched_up_message_slot_f[8];
extern const u32 is_psyched_up_message_slot_g[21];
extern const u32 revealed_its_true_power_message_slot_a[13];
extern const u32 revealed_its_true_power_message_slot_b[13];
extern const u32 revealed_its_true_power_message_slot_c[13];
extern const u32 revealed_its_true_power_message_slot_d[13];
extern const u32 revealed_its_true_power_message_slot_e[13];
extern const u32 revealed_its_true_power_message_slot_f[13];
extern const u32 roared_message_slot_a[5];
extern const u32 roared_message_slot_b[5];
extern const u32 roared_message_slot_c[5];
extern const u32 roared_message_slot_d[5];
extern const u32 roared_message_slot_e[5];
extern const u32 roared_message_slot_f[5];
extern const u32 texture_rect_table_slot_g[14];
extern const u32 used_hypnosis_message_slot_a[8];
extern const u32 used_hypnosis_message_slot_b[8];
extern const u32 used_hypnosis_message_slot_c[8];
extern const u32 used_hypnosis_message_slot_d[8];
extern const u32 used_hypnosis_message_slot_f[8];
extern const u8 away_message_slot_a[16];
extern const u8 away_message_slot_c[16];
extern const u8 away_message_slot_d[16];
extern const u8 away_message_slot_f[16];
extern const u8 could_not_steal_the_item_message_slot_a[52];
extern const u8 could_not_steal_the_item_message_slot_c[52];
extern const u8 could_not_steal_the_item_message_slot_d[52];
extern const u8 could_not_steal_the_item_message_slot_f[52];
extern const u8 garuda_slot_a_message_data[16];
extern const u8 garuda_slot_c_message_data[16];
extern const u8 garuda_slot_d_message_data[16];
extern const u8 garuda_slot_f_message_data[16];
extern const u8 item_message_slot_a[12];
extern const u8 item_message_slot_c[12];
extern const u8 item_message_slot_d[12];
extern const u8 item_message_slot_f[12];
extern const u8 led_a_merry_dance_message_slot_a[40];
extern const u8 led_a_merry_dance_message_slot_c[40];
extern const u8 led_a_merry_dance_message_slot_d[40];
extern const u8 led_a_merry_dance_message_slot_f[40];
extern const u8 stole_message_slot_a[16];
extern const u8 stole_message_slot_c[16];
extern const u8 stole_message_slot_d[16];
extern const u8 stole_message_slot_f[16];
extern const u8 went_berserk_message_slot_a[32];
extern const u8 went_berserk_message_slot_c[32];
extern const u8 went_berserk_message_slot_d[32];

extern ObjectNodeHeader *dungeon_menu_object;


extern u8 ability_list_heading_text[];
extern u8 atrocious_ability_text[];
extern u8 attack_down_resist_ability_text[];
extern s32 attack_saved_velocity_z[];
extern s16 attack_spell_used_flag[];
extern u8 *ball_charge_bracket_text_pointer;
extern s32 battle_message_buffer_cursor[];
extern u8 blinder_proof_ability_text[];
extern u8 brainwash_proof_ability_text[];
extern u8 central_effect_child_image_template[];
extern u8 confusion_proof_ability_text[];
extern u8 creature_summon_infix_text[9];
extern u8 creature_summon_suffix_text[15];
extern u8 electric_shock_ability_text[9];
extern u8 familiar_defeated_message[];
extern u8 floor_collapse_first_warning_text[];
extern s32 floor_collapse_node[];
extern u8 floor_collapse_second_warning_text[];
extern u8 floor_collapse_third_warning_text[];
extern u8 genus_change_fire_text[];
extern u8 genus_change_lead_text[];
extern u8 genus_change_other_target_lead_text[];
extern u8 genus_change_period[];
extern u8 genus_change_water_text[];
extern u8 griffon_slot_c_defeat_direction_frames[];
extern u8 grineut_slot_c_defeat_direction_frames[];
extern u8 grineut_slot_d_defeat_direction_frames[];
extern u8 grineut_slot_f_defeat_direction_frames[];
extern u8 growth_promoted_ability_text[];
extern u8 hard_ability_text[];
extern u8 holy_bell_expiry_message[];
extern u8 hp_increased_ability_text[];
extern u8 item_interaction_followup_direction_frames[];
extern u8 item_interaction_start_direction_frames[];
extern u8 magic_attack_increased_ability_text[];
extern u8 magic_ball_effect_lead_text[];
extern u8 magic_ball_effect_suffix_text[];
extern u8 magic_ball_no_charge_message[];
extern u8 magic_ball_use_message[];
extern u8 mp_consumption_decreased_ability_text[];
extern u8 mp_increased_ability_text[];
extern u8 paralysis_proof_ability_text[];
extern u8 player_attack_end_direction_frames[];
extern u8 player_attack_leap_direction_frames[];
extern u8 player_attack_strike_alt_direction_frames[];
extern u8 player_attack_strike_direction_frames[];
extern u8 player_attack_target_select_direction_frames[];
extern u8 poison_proof_ability_text[];
extern u8 quick_ability_text[];
extern u8 rustproof_ability_text[];
extern u8 sleep_proof_ability_text[];
extern u8 special_floor_callback_modules[9];
extern u8 spell_proof_ability_text[];
extern char stack_split_named_text[];
extern char stack_split_opening_text[];
extern char stack_split_unnamed_text[];
extern u8 strength_increased_ability_text[];
void battnel_action_resume_address(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 player_facing_camera_direction_frames[];
extern u8 player_item_render_update_address[];
void ashra_action_continuation_address(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 return_effect_sprite_source[];
s32 actor_fade_draw_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
s32 attached_fade_draw_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void destination_motion_resume_address(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
extern void *floor_exit_screen_rectangle;
extern u8 fusion_period[];
s32 ghosh_object_callback_2(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void golem_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern s8 jitter_phase_amplitudes[];
extern void *kid_effect_sprite_source;
extern u8 nyuel_frame_set_8[];
extern u8 player_facing_camera_end_direction_frames[];
extern u8 thrown_item_barong_catch;
extern u8 zu_action_direction_frames[];
extern s32 beldo_active_entity_stale_bank;
extern s16 beldo_command_ticks_stale_bank;
extern s32 beldo_effect_scripts_stale_bank;
extern s32 beldo_effect_stream_stale_bank;
extern u8 killer_slot_f_item_use_effect_direction_frames[];
extern u8 paired_move_fall_rise_direction_frames[];
extern u8 paired_move_idle_direction_frames[];
extern u8 paired_move_start_direction_frames[];
extern SpritePartCommand viewport_transition_sprite_source[];
s32 zu_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 zu_roar_direction_frames[];
extern u8 zu_timed_effect_return_direction_frames[];
extern u8 zu_timed_effect_wait_direction_frames[];

extern ActorActionHandler gravity_motion_callbacks[];
extern u8 zu_frame_set_3[];

extern s16 particle_quad_count;
extern ActorActionHandler floor_contact_callbacks[];
extern ActorActionHandler actor_gravity_callbacks[];
extern SpritePartTexture attached_effect_sprite_source;
extern SpritePartTexture chasing_star_first_trail_sprite_command;
extern SpritePartTexture chasing_star_second_sparkle_sprite_commands;
extern RECT timed_rectangle_effect_rect_init;
extern const u8 zu_slot_f_roar_suffix_text[20];
extern struct ActionLogEntry *beldo_reset_log_data_pointer;
extern struct ActionLogEntry view_marker_transition_log_script[];
extern u8 monster_slot_g_module_base[];
extern u8 mandara_wavy_strip_material[];
extern u8 manoeva_transform_refused_lead_text[];
extern s32 nyuel_cd_effect_resource_offsets;
extern void *nyuel_transition_sprite_source[];

extern SpritePartCommand circular_segment_sprite_source[];
extern s16 familiar_deployment_slots;
extern u8 arachne_slot_e_direction_frames[];
extern u8 arachne_slot_e_sleep_direction_frames[];
extern u8 barong_action_23_direction_frames[];
extern u8 barong_attack_frames[];
extern u8 barong_defeat_direction_frames[];
extern u8 barong_jump_start_frames[];
extern u8 barong_slot_b_direction_frames[];
extern u8 barong_slot_b_jump_landing_frames[];
extern u8 barong_slot_b_jump_takeoff_frames[];
extern u8 barong_slot_c_direction_frames[];
extern u8 barong_slot_c_jump_landing_frames[];
extern u8 barong_slot_c_jump_takeoff_frames[];
extern u8 barong_slot_f_direction_frames[];
extern u8 barong_slot_f_jump_landing_frames[];
extern u8 barong_slot_f_jump_takeoff_frames[];
extern ActorRecord barong_turn_probe_actor;
extern struct ActionLogEntry *beldo_directional_log_scripts_entry_2_alias[];
extern struct ActionLogEntry *beldo_reset_log_script_pointer;
extern u8 dungeon_baloon_ascent_lead_message[];
extern u8 garuda_paired_move_flight_frames[];
extern u8 garuda_paired_move_launch_frames[];
extern u8 glacier_hop_start_frames[];
extern u8 golem_action_24_direction_frames[];
extern u8 ifrit_strip_texture_rect_alias[];
extern u8 kewne_reset_direction_frames[];
extern u8 kewne_slot_d_reset_direction_frames[];
extern u8 kewne_slot_f_reset_direction_frames[];
extern u8 kewne_turn_hold_frames[];
extern u8 kewne_uncached_reset_direction_frames[];
extern DungeonItemEntry picket_slot_c_item_result[];
extern DungeonItemEntry picket_slot_d_item_result[];
extern u8 pulunpa_alternate_hop_landing_frames[];
extern u8 pulunpa_alternate_hop_takeoff_frames[];
extern u8 saber_hop_landing_frames[];
extern u8 saber_hop_launch_frames[];
extern u8 saber_slot_a_hop_landing_frames[];
extern u8 saber_slot_a_hop_launch_frames[];
extern u8 saber_slot_c_hop_landing_frames[];
extern u8 saber_slot_c_hop_launch_frames[];
extern u8 saber_slot_e_hop_landing_frames[];
extern u8 saber_slot_e_hop_launch_frames[];
extern u8 saber_slot_f_hop_landing_frames[];
extern u8 saber_slot_f_hop_launch_frames[];
extern u8 troll_form_13_attack_direction_frames[8];
extern u8 troll_form_14_attack_direction_frames[8];
extern u8 troll_slot_c_form_13_attack_direction_frames[8];
extern u8 troll_slot_c_form_13_dormant_direction_frames[];
extern u8 troll_slot_c_form_13_idle_direction_frames[];
extern u8 troll_slot_c_form_13_wake_direction_frames[];
extern u8 troll_slot_c_form_14_attack_direction_frames[8];
extern u8 troll_slot_c_form_14_dormant_direction_frames[];
extern u8 troll_slot_c_form_14_idle_direction_frames[];
extern u8 troll_slot_c_form_14_wake_direction_frames[];
extern u8 troll_slot_d_form_13_attack_direction_frames[8];
extern u8 troll_slot_d_form_14_attack_direction_frames[8];
extern u8 troll_slot_f_form_13_attack_direction_frames[8];
extern u8 troll_slot_f_form_14_attack_direction_frames[8];
extern u8 viper_item_grab_return_frames[];
extern u8 viper_slot_d_idle_direction_frames[];
extern u8 viper_staged_backstep_frames[8];
extern u8 viper_staged_leap_frames[8];
extern u8 weadog_landing_direction_frames[];
extern u8 weadog_projectile_attack_direction_frames[];
extern u8 accelerating_spin_sprite_source[];
extern char *actor_status_label_table[];
extern char *empty_mp_actor_status_label;
extern SpriteSourceEntry orbit_burst_effect_sprite_entries[];
extern char *positive_status_7_label;
extern SpritePartTexture pulsing_bolt_burst_part_texture;
extern SpritePartTexture pulsing_bolt_spell_part_texture;
extern u8 pulsing_effect_text[];
extern SpritePartTexture pulsing_orb_fade_part_textures[];
extern SpritePartTexture pulsing_orb_rectangle_part_texture;
extern u8 u_boat_frame_set_2[];
extern char *unaware_actor_status_label;

extern s32 alternate_spell_audio_cues[];
extern SpritePartCommand pulsing_effect_sprite_source[];
extern SpritePartCommand salam_particle_sprite_source;
extern SpritePartCommand linked_effect_segment_sprite_commands[];
extern SpritePartCommand pulsing_effect_ellipse_commands[];
extern char dungeon_familiar_command_direction_prompt_message[];
extern char dungeon_familiar_command_collar_buttons_label_message[];
extern const u8 no_effect_target_prefix[48];
extern const u8 no_effect_target_period[4];
extern u8 beldo_large_recovery_ready_flag;

#endif
