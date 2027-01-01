#ifndef DUNGEON_ITEM_H
#define DUNGEON_ITEM_H
#include "shared/sprite_part_command.h"

/* Prototypes of the functions defined in src/dungeon/item/. */
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* An item handler puts its work off when the target is the player (only feed_egg_to_monster does not ask).
 * update_category_action then calls it again with ITEM_TARGET_RESUMED: the player's address in the uncached
 * mirror of RAM. The comparison with the player's pointer fails this time and ITEM_TARGET_IS_RESUMED holds: the effect on
 * the player runs. Every other actor comes with its plain address. */
#define KSEG1_BASE 0xA0000000 /* start of the uncached mirror */
#define ITEM_TARGET_RESUMED(target) ((ActorRecord *)((u32)(target) | KSEG1_BASE))
#define ITEM_TARGET_IS_RESUMED(target) ((u32)(target) >= KSEG1_BASE)
#define ITEM_TARGET_PLAIN(target) ((ActorRecord *)((u32)(target) & ~0x20000000)) /* the plain address again */

typedef struct TerrainParticleEmitterBody {
    s16 origin_x;
    s16 origin_y;
    u16 height;
    s16 facing;
    s16 tick_count;
} TerrainParticleEmitterBody;

/* Node body of the completion countdown: a tick counter and the ticks left before the node is removed. */
typedef struct CompletionCountdownBody {
    u8 pad_0[8];
    s32 ticks_elapsed;
    u8 pad_C[4];
    s16 ticks_left;
} CompletionCountdownBody;

/* Body of the linked particle controller node: create_linked_particle_controller allocates the node and installs
 * update_linked_particle_effect_state as its update callback, which registers draw_linked_particle_effect_primitives
 * as the same node's draw callback. */
typedef struct LinkedParticleEffectBody {
    ActorRecord *owner;     /* 0x00: the actor the controller was created for; its property_flags bits 1/4/2 select the red/green/blue channels */
    u8 pad_04[4];
    s16 state;              /* 0x08 */
    u16 owner_facing;     /* 0x0A: the owner's facing, saved when the controller is created */
    s16 cycle;              /* 0x0C: advanced each update, wraps after 0x10; the draw adds it to the angle of each particle as two whole turns a count, so the ring does not turn */
    u8 hold_levels;         /* 0x0E: set when the progress count passes 0x40; full levels then stay full */
    u8 drawn_count;         /* 0x0F: the draw counts its quads here; an update that finds it zero removes the node */
    s8 levels[0x40];        /* 0x10: particle levels (the draw walks the first 32); [0x20] is the progress count */
} LinkedParticleEffectBody;

enum BurstParticleMode { BURST_PARTICLE_CENTER = 0, BURST_PARTICLE_SPOKE = 1 };

typedef struct RadialParticleBurstBody {
    u8 pad_00[0xE];
    s16 radial_mode;
    s16 tick_count;
    s16 x;
    s16 y;
    s16 z;
} RadialParticleBurstBody;

enum ViewFlashPhase { VIEW_FLASH_TO_TARGET = 0, VIEW_FLASH_RESTORE = 1 };

typedef struct ViewColorFlashState {
    SpriteColor target; /* target tint: the creator stores the packed word, the fade reads red, green and blue */
    s16 phase;
    s16 frames_remaining;
} ViewColorFlashState;

u8 *append_value_sign(s32 value, u8 *buffer);
struct ItemMenuPart;
struct ItemMenuPart *create_item_window_chain(struct ItemMenuPart **parts);
struct DungeonItemEntry;
u8 *append_item_name_with_affixes(struct DungeonItemEntry *item, u8 *text);
void create_view_color_flash(s32 target_color, s16 with_sound);
struct ObjectNodeHeader *find_pulunpa_in_ring(ActorRecord *entity);
s16 find_padded_rectangle(s32 pos_x, s32 pos_y);
s32 get_direction_to_player(ObjectPosition *target);
void advance_action_log_cursor(void);
struct ActionLogEntry;
struct ActionLogEntry *read_next_action_log_entry(void);
struct ActionLogEntry *step_back_action_log(void);
void disable_item_window(struct ObjectNodeHeader *node);
void close_item_window(struct ObjectNodeHeader *object);
void select_item_window_final_action(struct ObjectNodeHeader *node);
void restore_action_log_data_pointer(void);
void tick_monster_spawn_timer(void);

s32 use_item_to_apply_poison(ActorRecord *entity, struct DungeonItemEntry *item, s16 action_type);

void fade_cd_audio_fast(void);
void create_terrain_particle_emitter(s16 tile_x, s16 tile_y, s16 facing);

#include "dungeon/item/position.h"
#include "dungeon/item/monster_slot_types.h"

void display_message_after_actor_name(ActorRecord *actor, const u8 *message);

/* Callback entry points. */
s32 begin_return_magic_for_player_and_familiars(void);
/* The return effect borrows the actor until it releases or retires it. */
typedef struct ReturnMagicEffectBody {
    ActorRecord *actor;
    s16 phase;
    s16 ticks_left;
} ReturnMagicEffectBody;
void update_return_magic_sacrifice(ReturnMagicEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

u8 *append_article_n_before_fullwidth_vowel(u8 *dst, const u8 *character);
/* Functions and data declared for other files. */
ActorRecord *scan_actor_along_heading(ActorRecord *actor, s32 start_x, s32 start_y, s16 heading, s16 max_steps);

void append_packed_action_record(ActorRecord *actor, s32 action_code, s32 payload, s16 extra_byte);

struct ActionLogEntry *find_familiar_action_log_slot(s32 wanted_kind, s32 wanted_flag);
struct MonsterResourceSlot *find_or_retain_sprite_resource_slot(s32 requested_id, s32 requested_type);

s32 retain_spawn_resource(s32 species, s16 slot_type);

#include "shared/dungeon_item_entries.h"

#include "dungeon/item/message/text.h"
#include "shared/sprite_source.h"
#include "dungeon/item/state.h"

s32 use_item_to_restore_eyesight(ActorRecord *actor, DungeonItemEntry *item, s16 action_type);

void apply_actor_status_tint(s32 flags, SpriteColor *color);

s16 can_reach_adjacent_tile_at_height(s16 x0, s16 y0, s16 ground_height, s16 x1, s16 y1, s16 unused);
ActorRecord *find_adjacent_actor(ActorRecord *entity, u16 x, u16 y);
struct MonsterResourceSlot *find_monster_entry_by_type_and_id(s16 entry_id, s32 entry_type);
struct DungeonRoomEntry;
struct DungeonRoomEntry *get_active_room_entries(s16 room_index);
struct ObjectNodeHeader *create_item_window(struct ObjectNodeHeader *parent, s32 item_kind, char *text);
ActorRecord *probe_directional_neighbor(ActorRecord *entity, s32 x, s32 y, u32 direction);
u8 *identify_item_and_append_reveal_text(struct DungeonItemEntry *item, u8 *text_cursor);
void store_random_nibble(void);
struct ObjectNodeHeader *teleport_familiar_near_player(ActorRecord *actor, s16 familiar_slot);
s16 are_tiles_adjacent_no_cross_room_diagonal(s32 src_x, s32 src_y, s32 dst_x, s32 dst_y);

u8 *append_article_a_and_two_sevens(u8 *dst);
void spawn_floor_monster_from_table(s32 spawn_mode);
void tick_view_color_flash(ViewColorFlashState *flash);

s32 create_and_store_pending_actor_fade(void);

/* Type 1 entries are found but never counted down, type 3 entries are; other types are ignored. */
void decrement_monster_entry_count(s16 requested_id, s16 requested_type);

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
extern struct DungeonParameters owner_attached_color_effect_ellipse_parameters;
extern SpritePartCommand owner_attached_color_effect_sprite_source[1];
extern u8 enemy_level_up_message[];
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
extern u8 status_reset_lead_text[];
extern u8 status_reset_suffix_text[24];
typedef struct TextGlyphPair {
    u8 first;
    u8 second;
} TextGlyphPair;
extern TextGlyphPair text_glyph_pairs[53];
extern TextGlyphPair *text_glyph_pair_table_pointer;
extern u8 trap_hiding_fallback_message[];
extern u8 trap_reveal_message[];
extern u8 uncurse_first_equipment_message[];
extern u8 uncurse_nothing_cursed_message[];
extern u8 uncurse_second_equipment_message[];
extern const u8 *unseen_actor_name_pointer;
extern u8 *value_sign_text_pointer[];
extern u8 wake_actor_fallback_message[];
extern u8 weapon_upgrade_cursed_item_message[];
extern u8 weapon_upgrade_lead_text[];
extern u8 weapon_upgrade_no_equipment_message[];
extern u8 weapon_upgrade_period[];
extern u8 weapon_upgrade_space_text[];
extern u8 weapon_upgrade_wrong_item_message[];
extern u8 resolved_item_effect_message[];

ActorRecord *find_compatible_adjacent_actor(ActorRecord *entity, u16 x, u16 y);
void update_actors_player_awareness(s16 near_limit, s16 far_limit);

extern u8 egg_reversion_message[0x1E];
extern SpriteSourceEntry scattered_particle_sprite_source;

void set_text_glyph_pair_table(TextGlyphPair *glyph_pairs);
struct OwnerAttachedColorBody;
struct ObjectPosition;
struct SpriteFrameState;
void update_owner_attached_color_effect(struct OwnerAttachedColorBody *effect, struct ObjectPosition *position,
                                        struct SpriteFrameState *sprite);
struct DungeonItemEntry *select_item_record_pointer(s32 selector_id);

/* spawn_floor_monster_from_table uses spawn_mode to select placement or a table entry to preload. */
enum FloorSpawnMode {
    FLOOR_SPAWN_TIMED = 0, /* Place a random monster at least 33 tiles from the player by Manhattan distance */
    FLOOR_SPAWN_INITIAL = 1, /* Place a random monster during floor setup without the distance check */
    FLOOR_SPAWN_FIXED_BASE = 2, /* Add the table index to create that entry and remove its monster immediately */
};

/* Values of LinkedParticleEffectBody.hold_levels. */
enum LinkedParticleLevelMode {
    /* Restart particles at level zero when they reach 48 so they keep rising in cycles */
    LINKED_PARTICLES_RECYCLE_LEVELS = 0,
    /* After 64 updates, hold finished particles at 48 and skip drawing them until the effect disappears */
    LINKED_PARTICLES_HOLD_LEVELS = 1,
};

/* Layout of particle levels and progress in LinkedParticleEffectBody.levels. */
enum LinkedParticleLayout {
    LINKED_PARTICLE_COUNT = 32, /* Levels of particles, one for each step of the timer */
    LINKED_PROGRESS_INDEX = 0x20, /* Use the byte after the drawn levels to count updates before recycling stops */
};

#endif
