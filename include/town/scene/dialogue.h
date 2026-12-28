#ifndef TOWN_SCENE_DIALOGUE_H
#define TOWN_SCENE_DIALOGUE_H
struct SpriteFrameState;
struct ObjectPosition;
/* Declarations for the scene dialogue and messages, with some routines of the old minigame program. */

#include "common.h"

struct SceneObjectSet;
struct DungeonItemEntry;

/* old_snowball_show_tile_until_complete.c */
struct MenuLineBody;
void old_snowball_show_tile_until_complete(struct MenuLineBody *panel);

struct TextGlyphBody;
void old_snowball_retire_text_on_completion(struct TextGlyphBody *text);

/* append_string.c */
u8 *append_string(u8 *dst, u8 *src);

/* old_slots_draw_pay_lines.c */
struct PairedIndicators;
s32 old_slots_draw_pay_lines(struct PairedIndicators *indicators, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

/* copy_string.c */
u8 *copy_string(u8 *destination, const char *source);

/* start_event_message.c */
s32 reserve_event_sequence_and_advance(void);

/* install_scene_handler_and_close_dialogue.c */
s32 install_bar_script_and_reserve_sequence(void);

/* install_scene_handler_and_close_dialogue_second.c */
void *select_response_if_entry_flag_set(struct SceneObjectSet *set, s32 unused, s32 mode);

/* prepare_shared_text_buffer.c */
void *prepare_shared_text_buffer(const char *source);

/* reserve_town_seq_when_sbs32_pad08_clear.c */
s32 reserve_town_seq_when_sbs32_pad08_clear(void);

/* select_dialogue_with_override.c */
void *select_dialogue_with_flag_override(struct SceneObjectSet *set, s32 check_value, s32 selector);

/* select_text_by_current_message.c */
u8 *select_monster_hut_capacity_text(void);

/* select_next_dialogue_line.c */
s8 *select_next_dialogue_line(void);

/* select_message_text_marking_pad08.c */
char *select_message_text_marking_pad08(s32 unused_0, s32 unused_1, s32 person_id);

/* process_entry_or_start_message.c */
s32 apply_flagged_choice_or_reserve_sequence(struct SceneObjectSet *set, s32 entry_index);


/* The shop registration uses the same record array for each initializer. */
struct DungeonItemEntry *build_three_meal_entries(struct DungeonItemEntry *entries);
struct DungeonItemEntry *init_restaurant_meal_entries_16_to_18(struct DungeonItemEntry *entries);

extern u8 monster_hut_capacity_message[];
extern s8 home_storage_room_response[];
extern u8 hal_house_entry_flag_set_response[9];
extern char bar_theater_unnoticed_message[];
extern char bar_theater_dream_message[];
extern char bar_pad08_selector_18_message[];

extern u8 shared_text_buffer_suffix_text[];
extern s32 home_return_entry_value;

#endif
