#ifndef ENGINE_ENTITY_H
#define ENGINE_ENTITY_H
/* Entity operations and shared audio, display and resource helpers. */

#include "common.h"

struct ActorRecord;

/* 58 independent 24-byte initial-stat records end at monster_native_trait_masks.
 * The bytes copied by init_monster_from_stats are not presumed padding. */
typedef MonsterInitialStats EntityInitialStats;
extern EntityInitialStats initialStatsTable[58];

/* Species-indexed resident trait words, with two existing address aliases.
 * The complete upper bound is unknown; it is not the initial-stat count. */
extern s32 monster_native_trait_masks[];

/* Cumulative experience needed for each level, 100 words filling 0x800835E8..0x80083777 up to
 * entity_cubic_table_constant. BSS: build_cubic_cumulative_table builds it once at start-up
 * (initialize_hardware_and_game_state); the EXE bytes at this address lie past the loaded image
 * and never reach RAM, so values read from the file there are not the table. */
#include "engine/entity/experience_data.h"

#include "engine/entity/effect_slots.h"
struct DungeonItemEntry;

/* apply_entity_effects.c */
struct FamiliarRecord;
void apply_entity_effects(struct FamiliarRecord *creature);
void func_80041E70(void *entity);

/* build_cubic_cumulative_table.c */
void build_cubic_cumulative_table(void);

/* clear_scaled_cell_flags.c */
void clear_scripted_boundary_cells(void);

/* replay_actor_status_slots.c */
void replay_actor_status_slots(struct ActorRecord *actor);

/* apply_actor_template_and_direction.c */
void apply_actor_template_and_direction(struct ActorRecord *actor, s16 unused, struct DungeonItemEntry *item);

/* init_monster_from_stats.c */
void init_monster_from_stats(struct ActorRecord *actor, s16 monsterId);

short enqueue_audio_command(u16 command);
s32 clamp_sound_value_to_seven_bits(s16 value);
s32 lookup_level_experience_threshold(struct ActorRecord *actor, s16 index_offset);
struct SpritePartCommand *lookup_patterned_display_icon(s32 index);
struct SpritePartCommand *lookup_unpatterned_display_icon(s32 index);
void load_primary_optional_resource_descriptor(void);
s32 is_frame_packet_arena_overflowed(const u8 *cursor);
void set_audio_channel_program(unsigned char entry_index, unsigned char program);
void sort_signed_word_array(int count, int *words);
int read_audio_channel_control(int unused_0, short entry_index);

/* reset_story_mode_and_item_flags.c */
void reset_story_mode_and_item_flags(void);

/* reset_money_and_view_defaults.c */
void reset_money_and_view_defaults(void);

/* convert_first_visit_kewne_to_kewne.c */
void convert_first_visit_kewne_to_kewne(void);

/* set_troll_spawn_variant_code.c */
void set_troll_spawn_variant_code(struct ActorRecord *entity);

/* save_or_restore_game_options.c */
void save_or_restore_game_options(void);

/* test_spell_element_pattern.c */
s32 test_spell_element_pattern(s16 entry_id);

/* set_scaled_cell_flags.c */
void mark_scripted_boundary_cells(void);

/* set_monster_sprite_clut_by_class.c */
void set_monster_sprite_clut_by_class(struct ActorRecord *entity);

#include "shared/entity.h"

void map_familiar_spawn_variant_code(DungeonItemEntry *item);

s32 get_entity_class(ActorRecord *actor);
void copy_entity_record(ActorRecord *dst_record, struct FamiliarRecord *src_record);

#endif
