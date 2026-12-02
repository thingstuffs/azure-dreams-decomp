#ifndef DUNGEON_ITEM_H
#define DUNGEON_ITEM_H

/* Function contracts owned by src/dungeon/item/ (decision 74; maintained by tools/headers). */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
typedef struct S_807B09A0_0 {
    u16 origin_x;
    u16 origin_y;
    u16 height;
    s16 facing;
    union { u16 u16; u8 u8; } tick_count;
} TerrainParticleEmitterBody;

typedef struct RadialParticleBurstBody {
    u8 pad_00[0xE];
    s16 radial_mode;
    s16 tick_count;
    s16 x;
    s16 y;
    s16 z;
} RadialParticleBurstBody;

typedef struct ViewColorFlashState {
    u8 target_red;
    u8 target_green;
    u8 target_blue;
    u8 pad_03;
    s16 phase;
    s16 frames_remaining;
} ViewColorFlashState;

void *append_value_sign(s32 value, u8 *buffer);
struct S_800491F4;
struct S_800491F4 *create_item_window_chain(struct S_800491F4 **context);
struct DungeonItemEntry;
u8 *append_item_name_with_affixes(struct DungeonItemEntry *entry, u8 *value);
void create_view_color_flash(s32 payload, s16 trigger_event);
void *find_pulunpa_in_ring(ActorRecord *entity);
s32 find_padded_rectangle(s32 pos_x, s32 pos_y);
s32 get_direction_toward_target_position(s16 *target_pos);
void initialize_monster_script_counter(void);
void *advance_monster_timed_sequence(void);
s16 *read_monster_script_entry(void);
void disable_item_window(s32 object_addr);
void close_item_window(void *object);
void select_item_window_final_action(s32 object_addr);
void reset_timed_sequence_data(void);
void tick_monster_spawn_timer(void);




s32 use_item_to_apply_poison(ActorRecord *entity, struct DungeonItemEntry *item, s16 action_type);

void fade_cd_audio_fast(void);
void create_terrain_particle_emitter(s16 tile_x, s16 tile_y, s16 initial_value);


void *write_status_prefix_bytes(void *dst);
#include "dungeon/item/position.h"

void adjust_source_value_and_finalize(void *context, const void *source);

/* Callback entry points. */
s32 begin_return_magic_for_player_and_familiars(void);
struct S_800C2824_0;
struct S_800C2824_3;
void update_return_magic_sacrifice(struct S_800C2824_0 *effect, struct S_800C2824_3 *vertices, SpriteFrameState *sprite);


void *copy_fullwidth_vowel_bytes(void *dst, void *character);
/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
void *scan_actor_along_heading(ActorRecord *source, s32 start_x, s32 start_y, s16 heading, s16 max_steps);

void append_packed_action_record(void *object_ptr, s32 action_code, s32 payload, s32 extra_byte);

void *find_matching_action_record(s32 wanted_kind, s32 wanted_flag);
u8 *find_or_retain_sprite_resource_slot(s32 requested_id, s32 requested_type);

s32 retain_spawn_resource(s16 entry_type, s16 entry_key);


#include "shared/dungeon_item_entries.h"

#include "dungeon/item/message/text.h"
#include "shared/sprite_source.h"

s32 use_item_to_restore_eyesight(ActorRecord *entity, DungeonItemEntry *item, s16 effect);

void apply_monster_koyaw_data(s32 flags, s8 *dst);

struct ovl_1830850_81811168_DungeonObj81811168;
struct Object;
s32 can_reach_adjacent_tile_at_height(s16 x0, s16 y0, s16 check_param, s16 x1, s16 y1, s16 unused);
void *find_adjacent_actor(ActorRecord *entity, u16 x, u16 y);
u8 *find_monster_entry_by_type_and_id(s16 entry_id, s32 entry_type);
struct DungeonRoomEntry;
struct DungeonRoomEntry *get_active_room_entries(s16 entry_index);
struct ovl_1830850_81811168_DungeonObj81811168 *create_item_window(s32 parent_obj, s32 initial_value, s32 text_addr);
void *probe_directional_neighbor(void *entity, s32 x, s32 y, u32 direction);
u8 *append_item_reveal_text(struct Object *object, u8 *input_value);
void *teleport_familiar_near_player(void *object, s16 action_arg);
s16 test_neighbor_position_relation(s32 src_x, s32 src_y, s32 dst_x, s32 dst_y);

void *append_value_seven_suffix(u8 *dst);
void spawn_floor_monster_from_table(s32 spawn_mode);
void tick_view_color_flash(void *fade);

s32 create_and_store_pending_actor_fade(void);

void decrement_monster_entry_count(s16 requested_id, s16 requested_type);

extern u8 D_80083150[];
extern u8 attack_decrease_message[];
extern u8 attack_increase_message[];
extern u8 attack_restore_message[38];
extern u8 ball_charge_gain_fallback_message[];
extern u8 ball_charge_gain_lead_text[];
extern u8 ball_charge_gain_suffix_text[];
extern u8 defense_decrease_message[];
extern u8 defense_increase_message[];
extern u8 defense_restore_message[];
extern u8 directional_projectile_frame_indices[];
extern u8 egg_feeding_fallback_message[];
extern u8 egg_reversion_period[];
extern u8 egg_reversion_wrong_target_lead_text[];
extern u8 elevator_reveal_message[];
extern u8 enrage_other_actor_message[];
extern u8 enrage_party_member_message[];
extern u8 equipment_upgrade_action_sequence[];
extern u8 equipment_upgrade_cursed_item_message[];
extern u8 equipment_upgrade_lead_text[];
extern u8 equipment_upgrade_no_equipment_message[];
extern u8 equipment_upgrade_period[];
extern u8 equipment_upgrade_space_text[];
extern u8 eyesight_restored_message[];
extern u8 familiar_magic_drain_fallback_message[];
extern u8 familiar_magic_drain_message[41];
extern u8 familiar_magic_drain_player_message[];
extern u8 familiar_return_magic_floor_restriction_message[];
extern u8 flame_circle_message[];
extern u8 floor_flatten_fallback_message;
extern u8 floor_items_reveal_message[];
extern u8 floor_map_reveal_message[];
extern u8 frog_transformation_blocked_lead_text[];
extern u8 frog_transformation_fallback_message[];
extern u8 frog_transformation_message[];
extern u8 frog_transformation_period[];
extern u8 fusion_appearance_fix_lead_text[];
extern u8 fusion_appearance_fix_message[];
extern u8 fusion_appearance_fix_period[];
extern u8 ground_item_to_gold_middle_text[];
extern u8 ground_item_to_gold_period[];
extern u8 healing_item_fallback_message[];
extern u8 healing_item_full_hp_bonus_lead_text[];
extern u8 healing_item_period[];
extern u8 healing_item_recovery_lead_text[];
extern u8 identify_item_exclamation_text[];
extern u8 identify_item_middle_text[];
extern u8 indefinite_article_a_text[];
extern u8 indefinite_article_n_suffix_text[];
extern u8 item_reveal_closing_text[];
extern u8 item_reveal_middle_text[];
extern u8 item_target_action_fallback_message;
extern u8 level_decrease_message[28];
extern u8 luck_increase_message[];
extern u8 magic_drain_increase_fallback_message[];
extern u8 magic_drain_increase_message[];
extern u8 magic_drain_stop_fallback_message[];
extern u8 magic_drain_stop_message[];
extern u8 monster_equipment_lead_text[15];
extern u8 monster_equipment_other_target_lead_text[18];
extern u8 monster_equipment_period[];
extern u8 monster_equipment_space_text[];
extern u8 monster_location_reveal_message[];
extern u8 owner_attached_color_effect_ellipse_parameters[12];
extern u8 owner_attached_color_effect_sprite_source[12];
extern u8 party_level_up_message[];
extern u8 poison_applied_message[17];
extern u8 return_magic_cast_message[];
extern u8 return_magic_floor_restriction_message[];
extern u8 return_magic_refused_lead_text[];
extern u8 return_magic_refused_period[];
extern u8 return_magic_sacrifice_message[55];
extern u8 revive_fallback_message[];
extern u8 revive_message[34];
extern u8 room_holy_beam_fallback_message[];
extern u8 room_holy_beam_message[];
extern u8 slow_applied_message[];
extern u8 small_heal_period[];
extern u8 small_heal_recovery_lead_text[];
extern u8 speed_boost_message[24];
extern u8 status_reset_suffix_text[24];
extern s32 text_glyph_pair_table_pointer;
extern u8 trap_hiding_fallback_message[];
extern u8 trap_reveal_message[];
extern u8 uncurse_first_equipment_message[];
extern u8 uncurse_nothing_cursed_message[];
extern u8 uncurse_second_equipment_message[];
extern s32 unseen_actor_name_pointer;
extern u8 *value_sign_text_pointer[];
extern u8 wake_actor_fallback_message[];
extern u8 weapon_upgrade_cursed_item_message[];
extern u8 weapon_upgrade_lead_text[];
extern u8 weapon_upgrade_no_equipment_message[];
extern u8 weapon_upgrade_period[];
extern u8 weapon_upgrade_space_text[];
extern u8 weapon_upgrade_wrong_item_message[];
extern u8 D_80024024[];
extern u8 D_80164800[];
extern u8 D_8016A800[];

void *find_compatible_adjacent_actor(ActorRecord *entity, u16 x, u16 y);
void update_all_actor_proximity_flags(s16 near_limit, s16 far_limit);

extern u8 D_80024024[];
extern u8 D_80164800[];
extern u8 D_8016A800[];

extern u8 D_80024E5C[];
extern u8 D_800DDC42;

extern u8 egg_reversion_message[0x1E];
extern SpriteSourceEntry scattered_particle_sprite_source;

u8 *append_entity_display_text(void *record_arg, u8 *out);
u8 *clear_byte_and_advance(u8 *byte_ptr);

#endif
